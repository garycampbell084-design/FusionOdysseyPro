#include "DelayEngine.h"

#include <cmath>

DelayEngine::DelayEngine() = default;

DelayEngine::~DelayEngine() = default;

bool DelayEngine::prepare(
    double sampleRate,
    int maximumExpectedBlockSize,
    int channels)
{
    if (sampleRate <= 0.0 ||
        sampleRate > 96000.0 ||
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
    spec.numChannels = 1;

    leftDelay.prepare(spec);
    rightDelay.prepare(spec);

    reset();
    updateDelayLengths();

    return true;
}

void DelayEngine::reset()
{
    leftDelay.reset();
    rightDelay.reset();

    leftFilterState = 0.0f;
    rightFilterState = 0.0f;

    appliedLeftDelay = -1.0f;
    appliedRightDelay = -1.0f;
}

void DelayEngine::setDelayTime(float milliseconds)
{
    const float value =
        juce::jlimit(1.0f, 10000.0f, milliseconds);

    leftDelayMs.store(value);
    rightDelayMs.store(value);
}

void DelayEngine::setLeftDelayTime(float milliseconds)
{
    leftDelayMs.store(
        juce::jlimit(1.0f, 10000.0f, milliseconds)
    );
}

void DelayEngine::setRightDelayTime(float milliseconds)
{
    rightDelayMs.store(
        juce::jlimit(1.0f, 10000.0f, milliseconds)
    );
}

void DelayEngine::setTempo(float bpm)
{
    tempo.store(
        juce::jlimit(20.0f, 300.0f, bpm)
    );
}

void DelayEngine::setSyncEnabled(bool shouldSync)
{
    syncEnabled.store(shouldSync);
}

void DelayEngine::setNoteDivision(NoteDivision division)
{
    noteDivision.store(static_cast<int>(division));
}

void DelayEngine::setFeedback(float amount)
{
    feedback.store(
        juce::jlimit(0.0f, 0.95f, amount)
    );
}

void DelayEngine::setPingPong(bool shouldPingPong)
{
    pingPong.store(shouldPingPong);
}

void DelayEngine::setFilterCutoff(float frequency)
{
    filterCutoff.store(
        juce::jlimit(20.0f, 20000.0f, frequency)
    );
}

void DelayEngine::setWetDry(float mix)
{
    wetDry.store(
        juce::jlimit(0.0f, 1.0f, mix)
    );
}

void DelayEngine::setOutputLevel(float decibels)
{
    outputLevelDb.store(
        juce::jlimit(-24.0f, 12.0f, decibels)
    );
}

void DelayEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

float DelayEngine::getDelayTime() const
{
    return leftDelayMs.load();
}

float DelayEngine::getFeedback() const
{
    return feedback.load();
}

float DelayEngine::getWetDry() const
{
    return wetDry.load();
}

float DelayEngine::getTempo() const
{
    return tempo.load();
}

bool DelayEngine::isSyncEnabled() const
{
    return syncEnabled.load();
}

bool DelayEngine::isPingPongEnabled() const
{
    return pingPong.load();
}

bool DelayEngine::isEnabled() const
{
    return enabled.load();
}

float DelayEngine::getSyncedDelayMilliseconds() const
{
    const float millisecondsPerBeat =
        60000.0f / tempo.load();

    const auto division =
        static_cast<NoteDivision>(noteDivision.load());

    float beats = 1.0f;

    switch (division)
    {
        case NoteDivision::Whole:
            beats = 4.0f;
            break;

        case NoteDivision::Half:
            beats = 2.0f;
            break;

        case NoteDivision::Quarter:
            beats = 1.0f;
            break;

        case NoteDivision::Eighth:
            beats = 0.5f;
            break;

        case NoteDivision::Sixteenth:
            beats = 0.25f;
            break;

        case NoteDivision::DottedEighth:
            beats = 0.75f;
            break;

        case NoteDivision::QuarterTriplet:
            beats = 2.0f / 3.0f;
            break;
    }

    return millisecondsPerBeat * beats;
}

void DelayEngine::updateDelayTimes()
{
    if (currentSampleRate <= 0.0)
        return;

    const float leftMs =
        syncEnabled.load()
            ? getSyncedDelayMilliseconds()
            : leftDelayMs.load();

    const float rightMs =
        syncEnabled.load()
            ? getSyncedDelayMilliseconds()
            : rightDelayMs.load();

    const float maximumMs =
        static_cast<float>(
            (maximumDelaySamples - 1) *
            1000.0 / currentSampleRate
        );

    const float safeLeft =
        juce::jlimit(1.0f, maximumMs, leftMs);

    const float safeRight =
        juce::jlimit(1.0f, maximumMs, rightMs);

    if (safeLeft != appliedLeftDelay)
    {
        const float samples =
            safeLeft *
            static_cast<float>(currentSampleRate) /
            1000.0f;

        leftDelay.setDelay(samples);
        appliedLeftDelay = safeLeft;
    }

    if (safeRight != appliedRightDelay)
    {
        const float samples =
            safeRight *
            static_cast<float>(currentSampleRate) /
            1000.0f;

        rightDelay.setDelay(samples);
        appliedRightDelay = safeRight;
    }
}

void DelayEngine::updateDelayLengths()
{
    updateDelayTimes();
}

void DelayEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load() ||
        buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
    {
        return;
    }

    const int samples = buffer.getNumSamples();

    const int channels = juce::jmin(
        buffer.getNumChannels(),
        channelCount
    );

    if (channels <= 0 || samples > maximumBlockSize)
        return;

    updateDelayTimes();

    const float feedbackAmount = feedback.load();
    const float mix = wetDry.load();

    const float dryGain = 1.0f - mix;
    const float wetGain = mix;

    const float outputGain =
        juce::Decibels::decibelsToGain(
            outputLevelDb.load()
        );

    const float cutoff = juce::jmin(
        filterCutoff.load(),
        static_cast<float>(currentSampleRate * 0.45)
    );

    const float filterCoefficient =
        1.0f - std::exp(
            -2.0f * juce::MathConstants<float>::pi *
            cutoff / static_cast<float>(currentSampleRate)
        );

    const bool pingPongEnabled = pingPong.load();

    float* left = buffer.getWritePointer(0);

    float* right = channels > 1
        ? buffer.getWritePointer(1)
        : nullptr;

    for (int sample = 0; sample < samples; ++sample)
    {
        const float inputLeft = left[sample];

        const float inputRight =
            right != nullptr ? right[sample] : inputLeft;

        const float delayedLeft =
            leftDelay.popSample(0);

        const float delayedRight =
            channels > 1
                ? rightDelay.popSample(0)
                : leftDelay.popSample(0);

        // Smooth the feedback signal using a low-pass filter.
        leftFilterState +=
            filterCoefficient *
            (delayedLeft - leftFilterState);

        rightFilterState +=
            filterCoefficient *
            (delayedRight - rightFilterState);

        float feedbackLeft;
        float feedbackRight;

        if (pingPongEnabled && channels > 1)
        {
            feedbackLeft = rightFilterState;
            feedbackRight = leftFilterState;
        }
        else
        {
            feedbackLeft = leftFilterState;
            feedbackRight = rightFilterState;
        }

        leftDelay.pushSample(
            0,
            inputLeft + feedbackLeft * feedbackAmount
        );

        if (channels > 1)
        {
            rightDelay.pushSample(
                0,
                inputRight + feedbackRight * feedbackAmount
            );
        }

        left[sample] =
            (inputLeft * dryGain +
             delayedLeft * wetGain) * outputGain;

        if (right != nullptr)
        {
            right[sample] =
                (inputRight * dryGain +
                 delayedRight * wetGain) * outputGain;
        }
    }
}
