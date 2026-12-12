#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
// FusionDAW - GateEngine (Step 31)
//
// Noise gate / downward expander with linked stereo detection
// (both channels follow the louder channel's level, so the
// stereo image never wanders):
//
//   - above the threshold the gate is fully open (unity gain)
//   - below it, the signal is attenuated by
//     (threshold - level) * (1 - 1/ratio) dB, so ratio 1 is
//     "off", moderate ratios expand, and high ratios approach a
//     hard gate
//   - the range caps the maximum attenuation (the gate floor)
//   - attack is how fast the gate opens, hold keeps it open
//     after the signal drops, release is how fast it closes
//
// The gain computer runs per sample on a peak detector.
// getGainReductionDb() reports the current attenuation for
// meters and tests. Foundation limit: the detector is a simple
// absolute-value peak follower, not an RMS detector, and there
// is no lookahead or hysteresis band.
//==============================================================================

class GateEngine
{
public:
    GateEngine();
    ~GateEngine();

    bool prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void reset();

    void setThreshold(float decibels);   // -80 - 0 dB
    float getThreshold() const;

    void setRatio(float ratio);          // 1 - 20
    float getRatio() const;

    void setAttack(float milliseconds);  // 0.01 - 100 ms
    float getAttack() const;

    void setHold(float milliseconds);    // 0 - 1000 ms
    float getHold() const;

    void setRelease(float milliseconds); // 5 - 2000 ms
    float getRelease() const;

    void setRange(float decibels);       // floor, -100 - 0 dB
    float getRange() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    // Current attenuation in dB (0 or negative).
    float getGainReductionDb() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    std::atomic<float> thresholdDb { -40.0f };
    std::atomic<float> ratio { 4.0f };
    std::atomic<float> attackMs { 1.0f };
    std::atomic<float> holdMs { 50.0f };
    std::atomic<float> releaseMs { 150.0f };
    std::atomic<float> rangeDb { -60.0f };
    std::atomic<bool> enabled { true };

    std::atomic<float> gainReductionDb { 0.0f };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    float smoothedGain = 1.0f;
    int holdSamplesRemaining = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GateEngine)
};
