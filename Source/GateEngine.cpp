#include "GateEngine.h"

#include <cmath>

GateEngine::GateEngine() = default;
GateEngine::~GateEngine() = default;

bool GateEngine::prepare(
    double sampleRate, int maximumExpectedBlockSize, int channels)
{
    if (sampleRate <= 0.0 || maximumExpectedBlockSize <= 0 ||
        channels < 1 || channels > 2)
        return false;

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = channels;

    reset();
    return true;
}

void GateEngine::reset()
{
    smoothedGain = 1.0f;
    holdSamplesRemaining = 0;
    gainReductionDb.store(0.0f);
}

void GateEngine::setThreshold(float decibels)
{
    thresholdDb.store(juce::jlimit(-80.0f, 0.0f, decibels));
}

float GateEngine::getThreshold() const
{
    return thresholdDb.load();
}

void GateEngine::setRatio(float newRatio)
{
    ratio.store(juce::jlimit(1.0f, 20.0f, newRatio));
}

float GateEngine::getRatio() const
{
    return ratio.load();
}

void GateEngine::setAttack(float milliseconds)
{
    attackMs.store(juce::jlimit(0.01f, 100.0f, milliseconds));
}

float GateEngine::getAttack() const
{
    return attackMs.load();
}

void GateEngine::setHold(float milliseconds)
{
    holdMs.store(juce::jlimit(0.0f, 1000.0f, milliseconds));
}

float GateEngine::getHold() const
{
    return holdMs.load();
}

void GateEngine::setRelease(float milliseconds)
{
    releaseMs.store(juce::jlimit(5.0f, 2000.0f, milliseconds));
}

float GateEngine::getRelease() const
{
    return releaseMs.load();
}

void GateEngine::setRange(float decibels)
{
    rangeDb.store(juce::jlimit(-100.0f, 0.0f, decibels));
}

float GateEngine::getRange() const
{
    return rangeDb.load();
}

void GateEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool GateEngine::isEnabled() const
{
    return enabled.load();
}

float GateEngine::getGainReductionDb() const
{
    return gainReductionDb.load();
}

void GateEngine::processBlock(juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load())
        return;

    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin(
        buffer.getNumChannels(), channelCount);

    if (channels <= 0 || numSamples <= 0)
        return;

    const float threshold = thresholdDb.load();
    const float ratioValue = ratio.load();
    const float range = rangeDb.load();

    const float attackCoeff = static_cast<float>(
        1.0 - std::exp(-1.0 / (attackMs.load() * 0.001 *
                               currentSampleRate)));

    const float releaseCoeff = static_cast<float>(
        1.0 - std::exp(-1.0 / (releaseMs.load() * 0.001 *
                               currentSampleRate)));

    const int holdSamples = static_cast<int>(
        holdMs.load() * 0.001 * currentSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        // Linked detection: the loudest channel drives the gate.
        float peak = 0.0f;

        for (int ch = 0; ch < channels; ++ch)
            peak = juce::jmax(
                peak, std::abs(buffer.getSample(ch, i)));

        const float levelDb = juce::Decibels::gainToDecibels(
            peak, -100.0f);

        float targetGain = 1.0f;

        if (levelDb < threshold)
        {
            const float attenuationDb = juce::jmin(
                -range,
                (threshold - levelDb) *
                    (1.0f - 1.0f / ratioValue));

            targetGain = juce::Decibels::decibelsToGain(
                -attenuationDb);
        }

        if (levelDb >= threshold)
        {
            holdSamplesRemaining = holdSamples;
        }
        else if (holdSamplesRemaining > 0)
        {
            --holdSamplesRemaining;

            // While holding, never close further than we are.
            targetGain = juce::jmax(targetGain, smoothedGain);
        }

        // Opening (gain rising) follows the attack time, closing
        // follows the release time.
        const float coeff = targetGain > smoothedGain
            ? attackCoeff
            : releaseCoeff;

        smoothedGain += coeff * (targetGain - smoothedGain);

        for (int ch = 0; ch < channels; ++ch)
        {
            buffer.setSample(
                ch, i, buffer.getSample(ch, i) * smoothedGain);
        }
    }

    gainReductionDb.store(
        juce::Decibels::gainToDecibels(smoothedGain, -100.0f));
}
