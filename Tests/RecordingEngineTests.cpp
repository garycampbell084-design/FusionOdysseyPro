#include "RecordingEngine.h"
#include "AudioEngine.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <thread>

class TestDevice : public juce::AudioIODevice
{
public:
    TestDevice() : AudioIODevice("test", "test") {}
    juce::StringArray getOutputChannelNames() override { return {}; }
    juce::StringArray getInputChannelNames() override { return { "L", "R" }; }
    juce::Array<double> getAvailableSampleRates() override { return { 48000.0 }; }
    juce::Array<int> getAvailableBufferSizes() override { return { 64 }; }
    int getDefaultBufferSize() override { return 64; }
    juce::String open(const juce::BigInteger&, const juce::BigInteger&, double, int) override { return {}; }
    void close() override {}
    bool isOpen() override { return true; }
    void start(juce::AudioIODeviceCallback*) override {}
    void stop() override {}
    bool isPlaying() override { return true; }
    juce::String getLastError() override { return {}; }
    int getCurrentBufferSizeSamples() override { return 64; }
    double getCurrentSampleRate() override { return 48000.0; }
    int getCurrentBitDepth() override { return 24; }
    juce::BigInteger getActiveOutputChannels() const override { return {}; }
    juce::BigInteger getActiveInputChannels() const override
    {
        juce::BigInteger result;
        result.setRange(0, 2, true);
        return result;
    }
    int getOutputLatencyInSamples() override { return 0; }
    int getInputLatencyInSamples() override { return 0; }
};

int main()
{
    int failures = 0;
    const auto expect = [&failures](bool condition, const char* message)
    {
        if (! condition)
        {
            std::cerr << message << '\n';
            ++failures;
        }
    };

    RecordingEngine engine;
    juce::TemporaryFile take(".wav");
    juce::TemporaryFile existing(".wav");
    juce::TemporaryFile overflow(".wav");
    juce::TemporaryFile mismatch(".wav");
    juce::TemporaryFile callbackTake(".wav");
    juce::TemporaryFile missingInput(".wav");
    juce::TemporaryFile contested(".wav");
    if (! existing.getFile().replaceWithText("preserve"))
    {
        std::cerr << "Could not create existing-file test fixture\n";
        return 1;
    }

    expect(! engine.startRecording(existing.getFile(), 48000.0, 2)
           && existing.getFile().loadFileAsString() == "preserve",
           "Existing recordings must not be modified");
    expect(! engine.startRecording(take.getFile(), std::numeric_limits<double>::quiet_NaN(), 2),
           "Non-finite sample rates must be rejected");

    if (! engine.startRecording(take.getFile(), 48000.0, 2))
    {
        std::cerr << "Could not start test recording: " << engine.getLastError() << '\n';
        return 1;
    }
    expect(! engine.startRecording(mismatch.getFile(), 48000.0, 2) && engine.isRecording(),
           "A second start must not interrupt the active recording");

    juce::AudioBuffer<float> input(2, 256);
    input.clear();
    for (int i = 0; i < input.getNumSamples(); ++i)
    {
        input.setSample(0, i, 0.125f);
        input.setSample(1, i, -0.25f);
    }
    engine.processAudio(input, 100);
    engine.processAudio(input, 17);
    engine.stopRecording();
    expect(engine.getLastError().isEmpty(), "A valid recording should have no write error");

    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatReader> reader(
        format.createReaderFor(take.getFile().createInputStream().release(), true));
    if (reader == nullptr)
    {
        std::cerr << "Could not read the recorded WAV file\n";
        return 1;
    }
    expect(reader->lengthInSamples == 117 && reader->numChannels == 2
           && reader->sampleRate == 48000.0,
           "Recorded WAV must contain exactly the callback frames and channels");
    juce::AudioBuffer<float> recorded(2, 117);
    expect(reader->read(&recorded, 0, 117, 0, true, true), "Recorded WAV must be readable");
    expect(std::abs(recorded.getSample(0, 116) - 0.125f) < 0.00001f
           && std::abs(recorded.getSample(1, 116) + 0.25f) < 0.00001f,
           "Recorded samples must retain their input channels");
    reader.reset();

    if (! engine.startRecording(overflow.getFile(), 48000.0, 2))
        return 1;
    juce::AudioBuffer<float> oversized(2, 40000);
    oversized.clear();
    engine.processAudio(oversized);
    expect(engine.hasWriteError(), "FIFO overflow must be reported");
    engine.stopRecording();
    expect(engine.getLastError().containsIgnoreCase("overflow"), "Overflow error must persist after stop");

    if (! engine.startRecording(mismatch.getFile(), 48000.0, 2))
        return 1;
    juce::AudioBuffer<float> mono(1, 16);
    mono.clear();
    engine.processAudio(mono);
    expect(engine.hasWriteError(), "Channel mismatch must be reported");
    engine.stopRecording();

    if (! engine.startRecording(callbackTake.getFile(), 48000.0, 2))
        return 1;
    AudioEngine audioEngine;
    TestDevice device;
    audioEngine.setRecordingEngine(&engine);
    audioEngine.audioDeviceAboutToStart(&device);
    audioEngine.startRecording();
    juce::AudioBuffer<float> callbackInput(2, 400);
    for (int i = 0; i < callbackInput.getNumSamples(); ++i)
    {
        callbackInput.setSample(0, i, 0.125f);
        callbackInput.setSample(1, i, -0.25f);
    }
    audioEngine.audioDeviceIOCallbackWithContext(callbackInput.getArrayOfReadPointers(), 2,
                                                  nullptr, 0, 400, {});
    audioEngine.audioDeviceIOCallbackWithContext(callbackInput.getArrayOfReadPointers(), 2,
                                                  nullptr, 0, 7, {});
    audioEngine.stopRecording();
    engine.stopRecording();
    reader.reset(format.createReaderFor(callbackTake.getFile().createInputStream().release(), true));
    expect(reader != nullptr && reader->lengthInSamples == 407,
           "Audio callback must record all frames for larger and smaller device blocks");
    if (reader != nullptr && reader->lengthInSamples == 407)
    {
        juce::AudioBuffer<float> callbackRecorded(2, 407);
        expect(reader->read(&callbackRecorded, 0, 407, 0, true, true),
               "Callback recording must be readable");
        expect(std::abs(callbackRecorded.getSample(0, 399) - 0.125f) < 0.00001f
               && std::abs(callbackRecorded.getSample(1, 406) + 0.25f) < 0.00001f,
               "Callback recording must preserve samples across chunks");
    }
    reader.reset();

    if (! engine.startRecording(missingInput.getFile(), 48000.0, 2))
        return 1;
    audioEngine.startRecording();
    const float* incompleteInput[] = { callbackInput.getReadPointer(0), nullptr };
    audioEngine.audioDeviceIOCallbackWithContext(incompleteInput, 2, nullptr, 0, 7, {});
    expect(engine.hasWriteError(), "A missing active input must be reported");
    audioEngine.stopRecording();
    engine.stopRecording();

    RecordingEngine firstWriter;
    RecordingEngine secondWriter;
    std::atomic<bool> go { false };
    bool firstStarted = false, secondStarted = false;
    std::thread first([&]
    {
        while (! go.load(std::memory_order_acquire))
            std::this_thread::yield();
        firstStarted = firstWriter.startRecording(contested.getFile(), 48000.0, 1);
    });
    std::thread second([&]
    {
        while (! go.load(std::memory_order_acquire))
            std::this_thread::yield();
        secondStarted = secondWriter.startRecording(contested.getFile(), 48000.0, 1);
    });
    go.store(true, std::memory_order_release);
    first.join();
    second.join();
    expect(firstStarted != secondStarted, "Only one recorder may create a destination");
    firstWriter.stopRecording();
    secondWriter.stopRecording();

    return failures == 0 ? 0 : 1;
}
