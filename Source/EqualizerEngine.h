#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class EqualizerEngine
{
public:
    static constexpr int numberOfBands = 5;

    struct BandSettings
    {
        float frequency = 1000.0f;
        float gainDb = 0.0f;
        float q = 0.707f;
        bool enabled = true;
    };

    EqualizerEngine();
    ~EqualizerEngine();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int channels = 2
    );

    void reset();

    void setBandFrequency(int band, float frequency);
    void setBandGain(int band, float gainDb);
    void setBandQ(int band, float q);
    void setBandEnabled(int band, bool enabled);

    BandSettings getBandSettings(int band) const;

    void setLowCutEnabled(bool enabled);
    void setHighCutEnabled(bool enabled);

    void setLowCutFrequency(float frequency);
    void setHighCutFrequency(float frequency);

    void processBlock(juce::AudioBuffer<float>& buffer);

    double getSampleRate() const;

private:
    using Filter = juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>>;

    std::array<Filter, numberOfBands> bandFilters;

    Filter lowCutFilter;
    Filter highCutFilter;

    std::array<std::atomic<float>, numberOfBands> frequencies;
    std::array<std::atomic<float>, numberOfBands> gains;
    std::array<std::atomic<float>, numberOfBands> qValues;
    std::array<std::atomic<bool>, numberOfBands> bandEnabled;

    std::atomic<bool> lowCutEnabled { false };
    std::atomic<bool> highCutEnabled { false };

    std::atomic<float> lowCutFrequency { 40.0f };
    std::atomic<float> highCutFrequency { 16000.0f };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    // Step 56 thread-safety (chosen mechanism): the parameter
    // setters only store the atomic parameters above - they never
    // touch filter state. rebuildCoefficients() runs on the AUDIO
    // thread at the top of processBlock() (and from prepare(),
    // before processing starts), recomputing every band's
    // coefficients from the atomics. The audio thread is then the
    // only thread that ever writes filter state while processing
    // runs, so a UI coefficient change can never race a block; it
    // takes effect from the next block.
    void rebuildCoefficients();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EqualizerEngine)
};
