#include "LimiterEngine.h"

#include <cmath>

LimiterEngine::LimiterEngine() = default;
LimiterEngine::~LimiterEngine() = default;

bool LimiterEngine::prepare(
    double sampleRate, int maximumExpectedBlockSize, int channels)
{
    if (sampleRate <= 0.0 || maximumExpectedBlockSize <= 0 ||
        channels < 1 || channels > 2)
        return false;

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = channels;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize =
        static_cast<juce::uint32>(maximumBlockSize);
    spec.numChannels = 1;

    delayLeft.prepare(spec);
    delayRight.prepare(spec);

    appliedLookahead = -1.0f;
    updateDelay();
    reset();
    return true;
}

void LimiterEngine::reset()
{
    delayLeft.reset();
    delayRight.reset();
    currentGain = 1.0f;
    gainReductionDb.store(0.0f);
}

void LimiterEngine::setCeiling(float decibels)
{
    ceilingDb.store(juce::jlimit(-12.0f, 0.0f, decibels));
}

float LimiterEngine::getCeiling() const
{
    return ceilingDb.load();
}

void LimiterEngine::setRelease(float milliseconds)
{
    releaseMs.store(juce::jlimit(10.0f, 1000.0f, milliseconds));
}

float LimiterEngine::getRelease() const
{
    return releaseMs.load();
}

void LimiterEngine::setLookahead(float milliseconds)
{
    lookaheadMs.store(juce::jlimit(0.0f, 10.0f, milliseconds));
}

float LimiterEngine::getLookahead() const
{
    return lookaheadMs.load();
}

void LimiterEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool LimiterEngine::isEnabled() const
{
    return enabled.load();
}

float LimiterEngine::getGainReductionDb() const
{
    return gainReductionDb.load();
}

void LimiterEngine::updateDelay()
{
    const float lookahead = lookaheadMs.load();

    if (lookahead == appliedLookahead)
        return;

    appliedLookahead = lookahead;

    const float delaySamples = lookahead * 0.001f *
        static_cast<float>(currentSampleRate);

    delayLeft.setDelay(delaySamples);
    delayRight.setDelay(delaySamples);
}

void LimiterEngine::processBlock(juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load() ||
        buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin(
        buffer.getNumChannels(), channelCount);

    if (channels <= 0)
        return;

    updateDelay();

    const float ceiling = juce::Decibels::decibelsToGain(
        ceilingDb.load());

    // Attack ramps across a third of the lookahead window (or
    // instantly when there is no lookahead); release is a plain
    // exponential restore.
    const float lookaheadSamples = appliedLookahead * 0.001f *
        static_cast<float>(currentSampleRate);

    const float attackTimeSamples = juce::jmax(
        1.0f, lookaheadSamples / 3.0f);

    const float attackCoeff =
        1.0f - std::exp(-1.0f / attackTimeSamples);

    const float releaseCoeff = static_cast<float>(
        1.0 - std::exp(-1.0 / (releaseMs.load() * 0.001 *
                               currentSampleRate)));

    float* left = buffer.getWritePointer(0);
    float* right = channels > 1 ? buffer.getWritePointer(1)
                                : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inputLeft = left[i];
        const float inputRight =
            right != nullptr ? right[i] : inputLeft;

        // Linked peak detection on the undelayed input.
        const float peak = juce::jmax(
            std::abs(inputLeft), std::abs(inputRight));

        const float targetGain = peak > ceiling
            ? ceiling / peak
            : 1.0f;

        const float coeff = targetGain < currentGain
            ? attackCoeff
            : releaseCoeff;

        currentGain += coeff * (targetGain - currentGain);

        delayLeft.pushSample(0, inputLeft);
        const float delayedLeft = delayLeft.popSample(0);

        float outputLeft = delayedLeft * currentGain;

        // Safety clamp: the ceiling is a guarantee, not a goal.
        left[i] = juce::jlimit(-ceiling, ceiling, outputLeft);

        if (right != nullptr)
        {
            delayRight.pushSample(0, inputRight);
            const float delayedRight = delayRight.popSample(0);

            float outputRight = delayedRight * currentGain;

            right[i] = juce::jlimit(
                -ceiling, ceiling, outputRight);
        }
    }

    gainReductionDb.store(
        juce::Decibels::gainToDecibels(currentGain, -100.0f));
}
