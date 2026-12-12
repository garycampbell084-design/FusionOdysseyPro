#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
// FusionDAW - SaturationEngine (Step 32)
//
// Tape / tube / drive saturation with three waveshaping curves:
//
//   - Tape:  tanh - symmetric soft clipping, mostly odd harmonics
//   - Tube:  tanh of an asymmetric curve - adds even harmonics
//   - Drive: rational soft clip x / (1 + |x|) - brighter, harder
//
// The drive control is a pre-gain in dB, a one-pole tone control
// low-passes the wet signal, wet/dry mix blends it back, and an
// output trim sets the final level. All shaping is per sample.
//
// Foundation limit: there is NO oversampling, so hard driving at
// high frequencies will alias. That is the known next upgrade
// (juce::dsp::Oversampling) and is stated rather than hidden.
//==============================================================================

class SaturationEngine
{
public:
    enum class Mode
    {
        Tape = 0,
        Tube,
        Drive,
        NumModes
    };

    SaturationEngine();
    ~SaturationEngine();

    bool prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void reset();

    void setMode(Mode mode);
    Mode getMode() const;

    void setDrive(float decibels);       // 0 - 36 dB pre-gain
    float getDrive() const;

    void setTone(float tone);            // 0 (dark) - 1 (open)
    float getTone() const;

    void setMix(float mix);              // 0 - 1
    float getMix() const;

    void setOutputLevel(float decibels); // -24 - +12 dB
    float getOutputLevel() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    static float shapeSample(Mode mode, float sample);

    std::atomic<int> mode { static_cast<int>(Mode::Tape) };
    std::atomic<float> driveDb { 6.0f };
    std::atomic<float> tone { 1.0f };
    std::atomic<float> mix { 1.0f };
    std::atomic<float> outputDb { 0.0f };
    std::atomic<bool> enabled { true };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    float toneStateLeft = 0.0f;
    float toneStateRight = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SaturationEngine)
};
