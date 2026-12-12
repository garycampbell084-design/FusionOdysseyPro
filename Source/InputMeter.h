#pragma once

#include <JuceHeader.h>
#include "AudioEngine.h"

class InputMeter : public juce::Component,
                   public juce::Timer
{
public:
    explicit InputMeter(AudioEngine& engine);
    ~InputMeter() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void timerCallback() override;

    void setChannelCount(int numberOfChannels);
    void resetClipping();

private:
    AudioEngine& audioEngine;

    static constexpr int maximumChannels = 16;

    int channelCount = 2;

    float peakHold[maximumChannels] {};
    int peakHoldCounter[maximumChannels] {};

    juce::TextButton resetButton { "RESET CLIP" };

    void drawChannelMeter(
        juce::Graphics& g,
        int channel,
        juce::Rectangle<int> bounds
    );

    float getDecibels(float linearLevel) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(InputMeter)
};
