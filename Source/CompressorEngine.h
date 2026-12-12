#pragma once

#include <JuceHeader.h>
#include <atomic>

class CompressorEngine
{
public:
    CompressorEngine();
    ~CompressorEngine();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int channels = 2
    );

    void reset();

    void setThreshold(float decibels);
    void setRatio(float ratio);
    void setAttack(float milliseconds);
    void setRelease(float milliseconds);
    void setKnee(float decibels);
    void setMakeupGain(float decibels);
    void setWetDry(float mix);

    float getThreshold() const;
    float getRatio() const;
    float getAttack() const;
    float getRelease() const;
    float getKnee() const;
    float getMakeupGain() const;
    float getWetDry() const;

    float getGainReduction() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    juce::dsp::Compressor<float> compressor;

    std::atomic<float> threshold { -18.0f };
    std::atomic<float> ratio { 3.0f };
    std::atomic<float> attack { 10.0f };
    std::atomic<float> release { 100.0f };
    std::atomic<float> knee { 6.0f };
    std::atomic<float> makeupGain { 0.0f };
    std::atomic<float> wetDry { 1.0f };

    std::atomic<float> gainReduction { 0.0f };
    std::atomic<bool> enabled { true };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    juce::AudioBuffer<float> dryBuffer;

    void updateParameters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        CompressorEngine
    )
};
