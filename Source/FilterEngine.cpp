#include "FilterEngine.h"

FilterEngine::FilterEngine() = default;

FilterEngine::~FilterEngine() = default;

bool FilterEngine::prepare(
    double sampleRate,
    int maximumExpectedBlockSize,
    int channels)
{
    if (sampleRate <= 0.0 ||
        maximumExpectedBlockSize <= 0 ||
        channels < 1 ||
        channels > 2)
        return false;

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = channels;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize =
        static_cast<juce::uint32>(maximumBlockSize);
    spec.numChannels =
        static_cast<juce::uint32>(channelCount);

    filter.prepare(spec);
    filter.reset();

    updateFilter();

    return true;
}

void FilterEngine::reset()
{
    filter.reset();
}

void FilterEngine::setFilterType(FilterType type)
{
    filterType.store(static_cast<int>(type));
    updateFilter();
}

void FilterEngine::setCutoffFrequency(float frequency)
{
    const float maximumFrequency =
        static_cast<float>(currentSampleRate * 0.45);

    cutoffFrequency.store(
        juce::jlimit(20.0f, maximumFrequency, frequency)
    );

    updateFilter();
}

void FilterEngine::setResonance(float q)
{
    resonance.store(juce::jlimit(0.1f, 10.0f, q));
    updateFilter();
}

void FilterEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

FilterEngine::FilterType FilterEngine::getFilterType() const
{
    return static_cast<FilterType>(filterType.load());
}

float FilterEngine::getCutoffFrequency() const
{
    return cutoffFrequency.load();
}

float FilterEngine::getResonance() const
{
    return resonance.load();
}

bool FilterEngine::isEnabled() const
{
    return enabled.load();
}

void FilterEngine::updateFilter()
{
    if (currentSampleRate <= 0.0)
        return;

    const float frequency = cutoffFrequency.load();
    const float q = resonance.load();

    switch (getFilterType())
    {
        case FilterType::HighPass:
            *filter.state =
                *juce::dsp::IIR::Coefficients<float>::makeHighPass(
                    currentSampleRate,
                    frequency,
                    q
                );
            break;

        case FilterType::LowPass:
            *filter.state =
                *juce::dsp::IIR::Coefficients<float>::makeLowPass(
                    currentSampleRate,
                    frequency,
                    q
                );
            break;

        case FilterType::BandPass:
            *filter.state =
                *juce::dsp::IIR::Coefficients<float>::makeBandPass(
                    currentSampleRate,
                    frequency,
                    q
                );
            break;

        case FilterType::Notch:
            *filter.state =
                *juce::dsp::IIR::Coefficients<float>::makeNotch(
                    currentSampleRate,
                    frequency,
                    q
                );
            break;
    }
}

void FilterEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load() ||
        buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    if (buffer.getNumSamples() > maximumBlockSize ||
        buffer.getNumChannels() > channelCount)
        return;

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    filter.process(context);
}
