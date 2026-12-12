#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
// FusionDAW - LimiterEngine (Step 33)
//
// Brick-wall limiter with lookahead:
//
//   - the signal is delayed by the lookahead time (default
//     2 ms) while the gain computer watches the UNDELAYED input
//   - when an incoming peak would exceed the ceiling, the gain
//     ramps down across the lookahead window so the peak arrives
//     already tamed; release restores the gain afterwards
//   - a final safety clamp guarantees the output can never pass
//     the ceiling, whatever the ramp state
//
// getGainReductionDb() reports the current reduction for meters
// and tests. processBlock() accepts blocks of any length (the
// state is per-sample), which is what lets the offline master
// section in MasteringExportEngine run whole mixes through it.
//
// Foundation limits: detection is instantaneous peak, not
// true-peak (no oversampling / inter-sample detection), and
// bypassing the limiter removes the lookahead delay, so toggling
// it live shifts the signal by the lookahead time.
//==============================================================================

class LimiterEngine
{
public:
    LimiterEngine();
    ~LimiterEngine();

    bool prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void reset();

    void setCeiling(float decibels);     // -12 - 0 dB
    float getCeiling() const;

    void setRelease(float milliseconds); // 10 - 1000 ms
    float getRelease() const;

    void setLookahead(float milliseconds); // 0 - 10 ms
    float getLookahead() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    // Current gain reduction in dB (0 or negative).
    float getGainReductionDb() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    using DelayLineType = juce::dsp::DelayLine<
        float, juce::dsp::DelayLineInterpolationTypes::Linear>;

    DelayLineType delayLeft { 8192 };
    DelayLineType delayRight { 8192 };

    std::atomic<float> ceilingDb { -0.3f };
    std::atomic<float> releaseMs { 100.0f };
    std::atomic<float> lookaheadMs { 2.0f };
    std::atomic<bool> enabled { true };

    std::atomic<float> gainReductionDb { 0.0f };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    float currentGain = 1.0f;
    float appliedLookahead = -1.0f;

    void updateDelay();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LimiterEngine)
};
