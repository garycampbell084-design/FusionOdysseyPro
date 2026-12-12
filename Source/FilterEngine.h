#pragma once

#include <JuceHeader.h>
#include <atomic>

class FilterEngine
{
public:
    enum class FilterType
    {
        HighPass,
        LowPass,
        BandPass,
        Notch
    };

    FilterEngine();
    ~FilterEngine();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int channels = 2
    );

    void reset();

    void setFilterType(FilterType type);
    void setCutoffFrequency(float frequency);
    void setResonance(float q);
    void setEnabled(bool enabled);

    FilterType getFilterType() const;
    float getCutoffFrequency() const;
    float getResonance() const;
    bool isEnabled() const;

    void processBlock(juce::AudioBuffer<float>& buffer);

private:
    using Filter = juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>>;

    Filter filter;

    std::atomic<int> filterType {
        static_cast<int>(FilterType::LowPass)
    };

    std::atomic<float> cutoffFrequency { 10000.0f };
    std::atomic<float> resonance { 0.707f };
    std::atomic<bool> enabled { true };

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    void updateFilter();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterEngine)
};
