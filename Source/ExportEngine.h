#pragma once

#include <JuceHeader.h>

class ExportEngine
{
public:
    ExportEngine();

    bool exportAudio(
        const juce::AudioBuffer<float>& buffer,
        const juce::File& destination,
        double sampleRate,
        int bitDepth,
        const juce::String& format
    );

    bool exportWAV(
        const juce::AudioBuffer<float>& buffer,
        const juce::File& destination,
        double sampleRate,
        int bitDepth = 24
    );

    bool exportFLAC(
        const juce::AudioBuffer<float>& buffer,
        const juce::File& destination,
        double sampleRate,
        int bitDepth = 24
    );

    bool exportMP3(
        const juce::AudioBuffer<float>& buffer,
        const juce::File& destination,
        double sampleRate
    );

    juce::String getLastError() const;

private:
    bool writeAudioFile(
        const juce::AudioBuffer<float>& buffer,
        const juce::File& destination,
        double sampleRate,
        int bitDepth,
        juce::AudioFormat& format
    );

    juce::String lastError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportEngine)
};
