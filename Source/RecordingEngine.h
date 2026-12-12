#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <cstdint>

class RecordingEngine
{
public:
    RecordingEngine();
    ~RecordingEngine();

    // Start/stop and error queries must be serialized on the control thread.
    // The destination is created exclusively and is never overwritten.
    bool startRecording(
        const juce::File& destination,
        double sampleRate,
        int numberOfChannels
    );

    void stopRecording();

    bool isRecording() const;

    // Only one audio callback thread may submit data at a time.
    void processAudio(
        const juce::AudioBuffer<float>& inputBuffer
    );

    void processAudio(const juce::AudioBuffer<float>& inputBuffer, int numSamples);
    bool hasWriteError() const;

    juce::File getRecordingFile() const;

    juce::String getLastError() const;

private:
    std::unique_ptr<juce::TimeSliceThread> writerThread;

    std::unique_ptr<
        juce::AudioFormatWriter::ThreadedWriter
    > threadedWriter;

    // The audio callback reads this pointer only while
    // holding an active callback-gate reservation.
    std::atomic<
        juce::AudioFormatWriter::ThreadedWriter*
    > activeWriter { nullptr };

    // Highest bit means shutdown is closing the gate.
    // Remaining bits count active callbacks.
    static constexpr std::uint32_t closingBit = 0x80000000u;
    static constexpr std::uint32_t callbackCountMask = 0x7fffffffu;

    std::atomic<std::uint32_t> callbackGate { 0 };

    std::atomic<bool> recording { false };
    std::atomic<bool> fifoError { false };
    std::atomic<bool> diskError { false };
    std::atomic<bool> inputError { false };
    int channelCount = 0;

    juce::File recordingFile;
    juce::String lastError;

    // Callback-gate helpers
    bool acquireCallbackReservation();
    void releaseCallbackReservation();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        RecordingEngine
    )
};
