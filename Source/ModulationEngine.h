#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
// FusionDAW - ModulationEngine (Step 30)
//
// Chorus, flanger and phaser in one module:
//
//   - Chorus and phaser run on juce::dsp units (dsp::Chorus,
//     dsp::Phaser) with rate / depth / feedback / mix exposed.
//   - The flanger is hand-rolled: a short delay line (centre
//     2.5 ms) swept by an LFO, with feedback - the dsp library
//     has no dedicated flanger unit.
//
// One mode is active at a time. All parameters are atomics, so
// they can move from the UI while audio is running; the active
// unit's parameters are refreshed from the atomics every block.
//
// Foundation limits: the chorus centre delay is fixed at 7 ms,
// the flanger centre at 2.5 ms, and mode switches are not
// crossfaded (a short click is possible when switching live).
//==============================================================================

class ModulationEngine
{
public:
    enum class Mode
    {
        Chorus = 0,
        Flanger,
        Phaser,
        NumModes
    };

    ModulationEngine();
    ~ModulationEngine();

    bool prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void reset();

    void setMode(Mode mode);
    Mode getMode() const;

    void setRate(float rateHz);        // LFO rate, 0.05 - 10 Hz
    float getRate() const;

    void setDepth(float depth);        // 0 - 1
    float getDepth() const;

    void setFeedback(float feedback);  // -0.95 - 0.95
    float getFeedback() const;

    void setMix(float mix);            // 0 - 1
    float getMix() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    void processFlanger(juce::AudioBuffer<float>& buffer);

    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;

    using DelayLineType = juce::dsp::DelayLine<
        float, juce::dsp::DelayLineInterpolationTypes::Linear>;

    DelayLineType flangerDelayLeft { 8192 };
    DelayLineType flangerDelayRight { 8192 };

    double flangerPhase = 0.0;

    std::atomic<int> mode { static_cast<int>(Mode::Chorus) };
    std::atomic<float> rate { 1.0f };
    std::atomic<float> depth { 0.4f };
    std::atomic<float> feedback { 0.2f };
    std::atomic<float> mix { 0.5f };
    std::atomic<bool> enabled { true };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulationEngine)
};
