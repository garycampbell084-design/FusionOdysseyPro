#include "CompressorEngine.h"

CompressorEngine::CompressorEngine() = default;

CompressorEngine::~CompressorEngine() = default;

bool CompressorEngine::prepare(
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

    compressor.prepare(spec);

    dryBuffer.setSize(
        channelCount,
        maximumBlockSize
    );

    updateParameters();
    reset();

    return true;
}

void CompressorEngine::reset()
{
    compressor.reset();
    dryBuffer.clear();
    gainReduction.store(0.0f);
}

void CompressorEngine::setThreshold(float decibels)
{
    threshold.store(
        juce::jlimit(-60.0f, 0.0f, decibels)
    );

    updateParameters();
}

void CompressorEngine::setRatio(float value)
{
    ratio.store(
        juce::jlimit(1.0f, 20.0f, value)
    );

    updateParameters();
}

void CompressorEngine::setAttack(float milliseconds)
{
    attack.store(
        juce::jlimit(0.1f, 200.0f, milliseconds)
    );

    updateParameters();
}

void CompressorEngine::setRelease(float milliseconds)
{
    release.store(
        juce::jlimit(1.0f, 2000.0f, milliseconds)
    );

    updateParameters();
}

void CompressorEngine::setKnee(float decibels)
{
    knee.store(
        juce::jlimit(0.0f, 24.0f, decibels)
    );
}

void CompressorEngine::setMakeupGain(float decibels)
{
    makeupGain.store(
        juce::jlimit(-12.0f, 24.0f, decibels)
    );
}

void CompressorEngine::setWetDry(float mix)
{
    wetDry.store(
        juce::jlimit(0.0f, 1.0f, mix)
    );
}

float CompressorEngine::getThreshold() const
{
    return threshold.load();
}

float CompressorEngine::getRatio() const
{
    return ratio.load();
}

float CompressorEngine::getAttack() const
{
    return attack.load();
}

float CompressorEngine::getRelease() const
{
    return release.load();
}

float CompressorEngine::getKnee() const
{
    return knee.load();
}

float CompressorEngine::getMakeupGain() const
{
    return makeupGain.load();
}

float CompressorEngine::getWetDry() const
{
    return wetDry.load();
}

float CompressorEngine::getGainReduction() const
{
    return gainReduction.load();
}

void CompressorEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool CompressorEngine::isEnabled() const
{
    return enabled.load();
}

void CompressorEngine::updateParameters()
{
    compressor.setThreshold(threshold.load());
    compressor.setRatio(ratio.load());
    compressor.setAttack(attack.load());
    compressor.setRelease(release.load());
}

void CompressorEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load() ||
        buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    const int samples = juce::jmin(
        buffer.getNumSamples(),
        maximumBlockSize
    );

    const int channels = juce::jmin(
        buffer.getNumChannels(),
        channelCount
    );

    if (samples <= 0 || channels <= 0)
        return;

    // Preserve the original signal for wet/dry mixing.
    for (int channel = 0; channel < channels; ++channel)
    {
        dryBuffer.copyFrom(
            channel,
            0,
            buffer,
            channel,
            0,
            samples
        );
    }

    juce::dsp::AudioBlock<float> block(
        buffer.getArrayOfWritePointers(),
        static_cast<size_t>(channels),
        static_cast<size_t>(samples)
    );

    juce::dsp::ProcessContextReplacing<float> context(block);

    compressor.process(context);

    const float makeup =
        juce::Decibels::decibelsToGain(makeupGain.load());

    const float mix = wetDry.load();

    float maximumReduction = 0.0f;

    for (int channel = 0; channel < channels; ++channel)
    {
        float* wet = buffer.getWritePointer(channel);
        const float* dry = dryBuffer.getReadPointer(channel);

        for (int sample = 0; sample < samples; ++sample)
        {
            const float processed = wet[sample] * makeup;

            wet[sample] =
                dry[sample] * (1.0f - mix) +
                processed * mix;
        }
    }

    // Estimate block gain reduction from input/output peak levels.
    float inputPeak = 0.0f;
    float outputPeak = 0.0f;

    for (int channel = 0; channel < channels; ++channel)
    {
        const float* dry = dryBuffer.getReadPointer(channel);
        const float* wet = buffer.getReadPointer(channel);

        for (int sample = 0; sample < samples; ++sample)
        {
            inputPeak = juce::jmax(
                inputPeak,
                std::abs(dry[sample])
            );

            outputPeak = juce::jmax(
                outputPeak,
                std::abs(wet[sample])
            );
        }
    }

    if (inputPeak > 0.000001f && outputPeak > 0.000001f)
    {
        const float difference =
            juce::Decibels::gainToDecibels(inputPeak) -
            juce::Decibels::gainToDecibels(outputPeak);

        gainReduction.store(
            juce::jmax(0.0f, difference)
        );
    }
    else
    {
        gainReduction.store(0.0f);
    }
}
