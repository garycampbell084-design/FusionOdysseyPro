#pragma once

#include <JuceHeader.h>
#include <atomic>

class ReverbEngine
{
public:
    ReverbEngine();
    ~ReverbEngine();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int channels = 2
    );

    void reset();

    void setRoomSize(float value);
    void setDecayTime(float seconds);
    void setDamping(float value);
    void setPreDelay(float milliseconds);
    void setStereoWidth(float value);
    void setWetDry(float value);
    void setOutputLevel(float decibels);

    void setEnabled(bool enabled);
    bool isEnabled() const;

    float getRoomSize() const;
    float getDecayTime() const;
    float getDamping() const;
    float getPreDelay() const;
    float getStereoWidth() const;
    float getWetDry() const;
    float getOutputLevel() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    static constexpr int maximumPreDelaySamples = 192000;

    juce::dsp::Reverb reverb;

    juce::dsp::DelayLine<
        float,
        juce::dsp::DelayLineInterpolationTypes::Linear
    > preDelayLine { maximumPreDelaySamples };

    juce::AudioBuffer<float> dryBuffer;

    std::atomic<float> roomSize { 0.5f };
    std::atomic<float> decayTime { 2.5f };
    std::atomic<float> damping { 0.5f };
    std::atomic<float> preDelayMs { 20.0f };
    std::atomic<float> stereoWidth { 1.0f };
    std::atomic<float> wetDry { 0.3f };
    std::atomic<float> outputLevelDb { 0.0f };

    std::atomic<bool> enabled { true };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    float appliedRoomSize = -1.0f;
    float appliedDamping = -1.0f;
    float appliedWidth = -1.0f;
    float appliedPreDelay = -1.0f;

    void updateReverbParameters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverbEngine)
};
