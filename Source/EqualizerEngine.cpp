#include "EqualizerEngine.h"

EqualizerEngine::EqualizerEngine()
{
    const float defaults[numberOfBands] =
    {
        80.0f, 250.0f, 1000.0f, 4000.0f, 12000.0f
    };

    for (int i = 0; i < numberOfBands; ++i)
    {
        frequencies[i].store(defaults[i]);
        gains[i].store(0.0f);
        qValues[i].store(0.707f);
        bandEnabled[i].store(true);
    }
}

EqualizerEngine::~EqualizerEngine() = default;

bool EqualizerEngine::prepare(
    double sampleRate,
    int maximumExpectedBlockSize,
    int channels)
{
    if (sampleRate <= 0.0 ||
        maximumExpectedBlockSize <= 0 ||
        channels < 1 ||
        channels > 2)
    {
        return false;
    }

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = channels;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize =
        static_cast<juce::uint32>(maximumBlockSize);
    spec.numChannels =
        static_cast<juce::uint32>(channelCount);

    for (auto& filter : bandFilters)
    {
        filter.prepare(spec);
        filter.reset();
    }

    lowCutFilter.prepare(spec);
    highCutFilter.prepare(spec);

    lowCutFilter.reset();
    highCutFilter.reset();

    rebuildCoefficients();

    return true;
}

void EqualizerEngine::reset()
{
    for (auto& filter : bandFilters)
        filter.reset();

    lowCutFilter.reset();
    highCutFilter.reset();
}

void EqualizerEngine::setBandFrequency(
    int band,
    float frequency)
{
    if (band < 0 || band >= numberOfBands)
        return;

    const float maximumFrequency =
        static_cast<float>(currentSampleRate * 0.45);

    frequencies[band].store(
        juce::jlimit(20.0f, maximumFrequency, frequency)
    );
}

void EqualizerEngine::setBandGain(
    int band,
    float gainDb)
{
    if (band < 0 || band >= numberOfBands)
        return;

    gains[band].store(
        juce::jlimit(-18.0f, 18.0f, gainDb)
    );
}

void EqualizerEngine::setBandQ(
    int band,
    float q)
{
    if (band < 0 || band >= numberOfBands)
        return;

    qValues[band].store(
        juce::jlimit(0.1f, 10.0f, q)
    );
}

void EqualizerEngine::setBandEnabled(
    int band,
    bool enabled)
{
    if (band < 0 || band >= numberOfBands)
        return;

    bandEnabled[band].store(enabled);
}

EqualizerEngine::BandSettings
EqualizerEngine::getBandSettings(int band) const
{
    BandSettings settings;

    if (band < 0 || band >= numberOfBands)
        return settings;

    settings.frequency = frequencies[band].load();
    settings.gainDb = gains[band].load();
    settings.q = qValues[band].load();
    settings.enabled = bandEnabled[band].load();

    return settings;
}

void EqualizerEngine::setLowCutEnabled(bool enabled)
{
    lowCutEnabled.store(enabled);
}

void EqualizerEngine::setHighCutEnabled(bool enabled)
{
    highCutEnabled.store(enabled);
}

void EqualizerEngine::setLowCutFrequency(float frequency)
{
    lowCutFrequency.store(
        juce::jlimit(
            20.0f,
            static_cast<float>(currentSampleRate * 0.45),
            frequency
        )
    );
}

void EqualizerEngine::setHighCutFrequency(float frequency)
{
    highCutFrequency.store(
        juce::jlimit(
            20.0f,
            static_cast<float>(currentSampleRate * 0.45),
            frequency
        )
    );
}

void EqualizerEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumChannels() == 0 ||
        buffer.getNumSamples() == 0)
        return;

    // Pick up any parameter changes on this thread (see the
    // header note): coefficients are rebuilt here, never by the
    // setters, so filter state has exactly one writer.
    rebuildCoefficients();

    juce::dsp::AudioBlock<float> block(buffer);

    juce::dsp::ProcessContextReplacing<float> context(block);

    if (lowCutEnabled.load())
        lowCutFilter.process(context);

    for (int band = 0; band < numberOfBands; ++band)
    {
        if (bandEnabled[band].load())
            bandFilters[band].process(context);
    }

    if (highCutEnabled.load())
        highCutFilter.process(context);
}

double EqualizerEngine::getSampleRate() const
{
    return currentSampleRate;
}

void EqualizerEngine::rebuildCoefficients()
{
    if (currentSampleRate <= 0.0)
        return;

    for (int band = 0; band < numberOfBands; ++band)
    {
        *bandFilters[band].state =
            *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                currentSampleRate,
                frequencies[band].load(),
                qValues[band].load(),
                juce::Decibels::decibelsToGain(gains[band].load())
            );
    }

    *lowCutFilter.state =
        *juce::dsp::IIR::Coefficients<float>::makeHighPass(
            currentSampleRate,
            lowCutFrequency.load(),
            0.707f
        );

    *highCutFilter.state =
        *juce::dsp::IIR::Coefficients<float>::makeLowPass(
            currentSampleRate,
            highCutFrequency.load(),
            0.707f
        );
}
