#pragma once

#include <JuceHeader.h>
#include <vector>
#include <atomic>

class WaveformDisplay : public juce::Component,
                        public juce::Timer
{
public:
    WaveformDisplay();
    ~WaveformDisplay() override;

    // Load an audio file and prepare its waveform.
    bool loadAudioFile(const juce::File& audioFile);

    // Clear the current waveform.
    void clearWaveform();

    // Set the waveform color.
    void setWaveformColour(juce::Colour colour);

    // Set the background color.
    void setBackgroundColour(juce::Colour colour);

    // Set the playhead position from 0.0 to 1.0.
    void setPlayheadPosition(double position);

    // Enable or disable waveform animation.
    void setLiveMode(bool enabled);

    // Add incoming audio samples to the live waveform.
    void addLiveSamples(
        const float* samples,
        int numberOfSamples
    );

    // Set zoom level.
    void setZoom(double zoom);

    // Set horizontal scroll position.
    void setScrollPosition(double position);

    // Component drawing.
    void paint(juce::Graphics& g) override;
    void resized() override;

    // Live waveform timer.
    void timerCallback() override;

private:
    static constexpr int waveformResolution = 4096;
    static constexpr int liveBufferSize = 8192;

    std::vector<float> waveformPeaks;

    std::vector<float> livePeaks;

    std::atomic<int> liveWritePosition { 0 };

    std::atomic<double> playheadPosition { 0.0 };

    std::atomic<bool> liveMode { false };

    double zoomLevel = 1.0;
    double scrollPosition = 0.0;

    juce::Colour waveformColour =
        juce::Colour::fromRGB(45, 190, 130);

    juce::Colour backgroundColour =
        juce::Colour::fromRGB(24, 27, 33);

    juce::Colour centerLineColour =
        juce::Colour::fromRGB(70, 75, 85);

    juce::AudioFormatManager formatManager;

    juce::String loadedFileName;

    juce::CriticalSection waveformLock;

    void drawWaveform(
        juce::Graphics& g,
        juce::Rectangle<int> bounds
    );

    void drawLiveWaveform(
        juce::Graphics& g,
        juce::Rectangle<int> bounds
    );

    void drawCenterLine(
        juce::Graphics& g,
        juce::Rectangle<int> bounds
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};
