#pragma once

#include <JuceHeader.h>
#include <atomic>

class DelayEngine
{
public:
    enum class NoteDivision
    {
        Whole,
        Half,
        Quarter,
        Eighth,
        Sixteenth,
        DottedEighth,
        QuarterTriplet
    };

    DelayEngine();
    ~DelayEngine();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int channels = 2
    );

    void reset();

    void setDelayTime(float milliseconds);
    void setLeftDelayTime(float milliseconds);
    void setRightDelayTime(float milliseconds);

    void setTempo(float bpm);
    void setSyncEnabled(bool enabled);
    void setNoteDivision(NoteDivision division);

    void setFeedback(float amount);
    void setPingPong(bool enabled);
    void setFilterCutoff(float frequency);

    void setWetDry(float mix);
    void setOutputLevel(float decibels);
    void setEnabled(bool enabled);

    float getDelayTime() const;
    float getFeedback() const;
    float getWetDry() const;
    float getTempo() const;

    bool isSyncEnabled() const;
    bool isPingPongEnabled() const;
    bool isEnabled() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    using DelayLineType = juce::dsp::DelayLine<
        float,
        juce::dsp::DelayLineInterpolationTypes::Linear
    >;

    static constexpr int maximumDelaySamples = 960000;

    DelayLineType leftDelay { maximumDelaySamples };
    DelayLineType rightDelay { maximumDelaySamples };

    std::atomic<float> leftDelayMs { 350.0f };
    std::atomic<float> rightDelayMs { 350.0f };

    std::atomic<float> tempo { 120.0f };
    std::atomic<float> feedback { 0.35f };
    std::atomic<float> filterCutoff { 12000.0f };
    std::atomic<float> wetDry { 0.3f };
    std::atomic<float> outputLevelDb { 0.0f };

    std::atomic<int> noteDivision {
        static_cast<int>(NoteDivision::Quarter)
    };

    std::atomic<bool> syncEnabled { false };
    std::atomic<bool> pingPong { false };
    std::atomic<bool> enabled { true };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    float leftFilterState = 0.0f;
    float rightFilterState = 0.0f;

    float appliedLeftDelay = -1.0f;
    float appliedRightDelay = -1.0f;

    void updateDelayTimes();
    void updateDelayLengths();

    float getSyncedDelayMilliseconds() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DelayEngine)
};
