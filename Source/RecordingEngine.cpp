#include "RecordingEngine.h"

#include <cmath>
#include <cstdio>

namespace
{
    class CheckedOutputStream : public juce::OutputStream
    {
    public:
        CheckedOutputStream(std::FILE* fileStream, std::atomic<bool>& errorFlag)
            : stream(fileStream), error(errorFlag) {}

        ~CheckedOutputStream() override
        {
            flush();
            if (std::fclose(stream) != 0)
                error.store(true, std::memory_order_relaxed);
        }

        void flush() override
        {
            if (std::fflush(stream) != 0)
                error.store(true, std::memory_order_relaxed);
        }

        juce::int64 getPosition() override
        {
           #if JUCE_WINDOWS
            const auto position = _ftelli64(stream);
           #else
            const auto position = ftello(stream);
           #endif
            if (position < 0)
                error.store(true, std::memory_order_relaxed);
            return static_cast<juce::int64>(position);
        }

        bool setPosition(juce::int64 position) override
        {
           #if JUCE_WINDOWS
            const bool ok = position >= 0 && _fseeki64(stream, position, SEEK_SET) == 0;
           #else
            const bool ok = position >= 0 && fseeko(stream, static_cast<off_t>(position), SEEK_SET) == 0;
           #endif
            if (! ok)
                error.store(true, std::memory_order_relaxed);
            return ok;
        }

        bool write(const void* data, size_t size) override
        {
            const bool ok = std::fwrite(data, 1, size, stream) == size;
            if (! ok)
                error.store(true, std::memory_order_relaxed);
            return ok;
        }

    private:
        std::FILE* stream;
        std::atomic<bool>& error;
    };

    std::FILE* openNewFile(const juce::File& destination)
    {
       #if JUCE_WINDOWS
        std::FILE* stream = nullptr;
        _wfopen_s(&stream, destination.getFullPathName().toWideCharPointer(), L"wbx");
        return stream;
       #else
        return std::fopen(destination.getFullPathName().toRawUTF8(), "wbx");
       #endif
    }
}

//==============================================================
// Constructor
//==============================================================

RecordingEngine::RecordingEngine()
{
    writerThread = std::make_unique<juce::TimeSliceThread>(
        "Fusion DAW Recording Writer"
    );

    writerThread->startThread();
}

//==============================================================
// Destructor
//==============================================================

RecordingEngine::~RecordingEngine()
{
    stopRecording();

    if (writerThread != nullptr)
        writerThread->stopThread(5000);
}

//==============================================================
// Acquire callback reservation
//==============================================================

bool RecordingEngine::acquireCallbackReservation()
{
    std::uint32_t current = callbackGate.load(
        std::memory_order_acquire
    );

    for (;;)
    {
        // Shutdown has closed the gate.
        if ((current & closingBit) != 0)
            return false;

        // Protect against counter overflow.
        if ((current & callbackCountMask) == callbackCountMask)
            return false;

        const std::uint32_t desired = current + 1;

        if (callbackGate.compare_exchange_weak(
                current,
                desired,
                std::memory_order_acquire,
                std::memory_order_relaxed))
        {
            return true;
        }

        // On failure, compare_exchange updates current.
        // Retry using the newly observed value.
    }
}

//==============================================================
// Release callback reservation
//==============================================================

void RecordingEngine::releaseCallbackReservation()
{
    callbackGate.fetch_sub(
        1,
        std::memory_order_release
    );
}

//==============================================================
// Start recording
//==============================================================

bool RecordingEngine::startRecording(
    const juce::File& destination,
    double requestedSampleRate,
    int numberOfChannels)
{
    if (isRecording())
    {
        lastError = "Recording is already active.";
        return false;
    }

    stopRecording();

    lastError.clear();
    fifoError.store(false, std::memory_order_relaxed);
    diskError.store(false, std::memory_order_relaxed);
    inputError.store(false, std::memory_order_relaxed);

    if (! std::isfinite(requestedSampleRate) || requestedSampleRate <= 0.0)
    {
        lastError = "Invalid sample rate.";
        return false;
    }

    if (numberOfChannels < 1)
    {
        lastError = "Invalid number of input channels.";
        return false;
    }

    if (destination == juce::File())
    {
        lastError = "Invalid recording destination.";
        return false;
    }

    if (destination.exists())
    {
        lastError = "Recording destination already exists.";
        return false;
    }

    if (writerThread == nullptr ||
        !writerThread->isThreadRunning())
    {
        lastError = "Recording writer thread is not running.";
        return false;
    }

    if (!destination.getParentDirectory().createDirectory())
    {
        lastError = "Could not create recording directory.";
        return false;
    }

    juce::WavAudioFormat wavFormat;

    auto* fileStream = openNewFile(destination);
    if (fileStream == nullptr)
    {
        lastError = "Could not create destination WAV file; it may already exist or be inaccessible.";
        return false;
    }

    std::unique_ptr<juce::OutputStream> outputStream =
        std::make_unique<CheckedOutputStream>(fileStream, diskError);

    juce::AudioFormatWriterOptions options;

    options = options
        .withSampleRate(requestedSampleRate)
        .withNumChannels(numberOfChannels)
        .withBitsPerSample(24);

    auto writer = wavFormat.createWriterFor(
        outputStream,
        options
    );

    if (writer == nullptr)
    {
        lastError = "Could not create WAV format writer.";
        return false;
    }

    recordingFile = destination;
    channelCount = numberOfChannels;

    auto newThreadedWriter =
        std::make_unique<
            juce::AudioFormatWriter::ThreadedWriter
        >(
            writer.release(),
            *writerThread,
            32768
        );

    if (newThreadedWriter == nullptr)
    {
        lastError = "Could not create threaded writer.";
        return false;
    }

    // Publish the new writer before reopening the gate.

    threadedWriter = std::move(newThreadedWriter);

    activeWriter.store(
        threadedWriter.get(),
        std::memory_order_release
    );

    // All previous callbacks have drained because stopRecording()
    // closed and drained the gate before this new session.
    callbackGate.store(
        0,
        std::memory_order_release
    );

    recording.store(
        true,
        std::memory_order_release
    );

    return true;
}

//==============================================================
// Stop recording
//==============================================================

void RecordingEngine::stopRecording()
{
    if (recording.exchange(false, std::memory_order_acq_rel))
        lastError.clear();

    // Close the gate before detaching the writer.
    callbackGate.fetch_or(
        closingBit,
        std::memory_order_acq_rel
    );

    activeWriter.exchange(
        nullptr,
        std::memory_order_acq_rel
    );

    // Wait until every callback that entered before closure
    // has released its reservation.
    while ((callbackGate.load(std::memory_order_acquire)
            & callbackCountMask) != 0)
    {
        juce::Thread::sleep(1);
    }

    // No callback can now be using the writer.
    threadedWriter.reset();
}

//==============================================================
// Recording status
//==============================================================

bool RecordingEngine::isRecording() const
{
    return recording.load(std::memory_order_acquire);
}

//==============================================================
// Process incoming audio
//==============================================================

void RecordingEngine::processAudio(
    const juce::AudioBuffer<float>& inputBuffer)
{
    processAudio(inputBuffer, inputBuffer.getNumSamples());
}

void RecordingEngine::processAudio(const juce::AudioBuffer<float>& inputBuffer, int numSamples)
{
    if (!recording.load(std::memory_order_acquire))
        return;

    if (!acquireCallbackReservation())
        return;

    // Every successful reservation must be released.
    // Keep the callback body to one exit path.

    auto* writer = activeWriter.load(
        std::memory_order_acquire
    );

    if (writer != nullptr &&
        recording.load(std::memory_order_acquire))
    {
        if (inputBuffer.getNumChannels() < channelCount || numSamples < 0
            || numSamples > inputBuffer.getNumSamples())
            inputError.store(true, std::memory_order_relaxed);
        else if (! writer->write(inputBuffer.getArrayOfReadPointers(), numSamples))
            fifoError.store(true, std::memory_order_relaxed);
    }

    releaseCallbackReservation();
}

bool RecordingEngine::hasWriteError() const
{
    return fifoError.load(std::memory_order_relaxed)
        || diskError.load(std::memory_order_relaxed)
        || inputError.load(std::memory_order_relaxed);
}

//==============================================================
// Recording file
//==============================================================

juce::File RecordingEngine::getRecordingFile() const
{
    return recordingFile;
}

//==============================================================
// Last error
//==============================================================

juce::String RecordingEngine::getLastError() const
{
    if (diskError.load(std::memory_order_relaxed))
        return "Writing the recording file failed.";
    if (fifoError.load(std::memory_order_relaxed))
        return "Recording buffer overflow; audio was lost.";
    if (inputError.load(std::memory_order_relaxed))
        return "Recording input did not match the configured channels or block size.";
    return lastError;
}
