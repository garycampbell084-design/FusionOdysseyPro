#include "ModulationEngine.h"

#include <cmath>

ModulationEngine::ModulationEngine() = default;
ModulationEngine::~ModulationEngine() = default;

bool ModulationEngine::prepare(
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
    spec.numChannels = static_cast<juce::uint32>(channelCount);

    chorus.prepare(spec);
    phaser.prepare(spec);

    juce::dsp::ProcessSpec monoSpec = spec;
    monoSpec.numChannels = 1;

    flangerDelayLeft.prepare(monoSpec);
    flangerDelayRight.prepare(monoSpec);

    reset();
    return true;
}

void ModulationEngine::reset()
{
    chorus.reset();
    phaser.reset();
    flangerDelayLeft.reset();
    flangerDelayRight.reset();
    flangerPhase = 0.0;
}

void ModulationEngine::setMode(Mode newMode)
{
    mode.store(juce::jlimit(
        0, static_cast<int>(Mode::NumModes) - 1,
        static_cast<int>(newMode)));
}

ModulationEngine::Mode ModulationEngine::getMode() const
{
    return static_cast<Mode>(mode.load());
}

void ModulationEngine::setRate(float rateHz)
{
    rate.store(juce::jlimit(0.05f, 10.0f, rateHz));
}

float ModulationEngine::getRate() const
{
    return rate.load();
}

void ModulationEngine::setDepth(float newDepth)
{
    depth.store(juce::jlimit(0.0f, 1.0f, newDepth));
}

float ModulationEngine::getDepth() const
{
    return depth.load();
}

void ModulationEngine::setFeedback(float newFeedback)
{
    feedback.store(juce::jlimit(-0.95f, 0.95f, newFeedback));
}

float ModulationEngine::getFeedback() const
{
    return feedback.load();
}

void ModulationEngine::setMix(float newMix)
{
    mix.store(juce::jlimit(0.0f, 1.0f, newMix));
}

float ModulationEngine::getMix() const
{
    return mix.load();
}

void ModulationEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool ModulationEngine::isEnabled() const
{
    return enabled.load();
}

void ModulationEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load() ||
        buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    if (buffer.getNumSamples() > maximumBlockSize ||
        buffer.getNumChannels() > channelCount)
        return;

    const auto activeMode = getMode();

    if (activeMode == Mode::Flanger)
    {
        processFlanger(buffer);
        return;
    }

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    if (activeMode == Mode::Chorus)
    {
        chorus.setRate(rate.load());
        chorus.setDepth(depth.load());
        chorus.setCentreDelay(7.0f);
        chorus.setFeedback(feedback.load());
        chorus.setMix(mix.load());
        chorus.process(context);
    }
    else
    {
        phaser.setRate(rate.load());
        phaser.setDepth(depth.load());
        phaser.setCentreFrequency(800.0f);
        phaser.setFeedback(feedback.load());
        phaser.setMix(mix.load());
        phaser.process(context);
    }
}

void ModulationEngine::processFlanger(
    juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin(
        buffer.getNumChannels(), channelCount);

    const float rateHz = rate.load();
    const float depthAmount = depth.load();
    const float feedbackAmount = feedback.load();
    const float mixAmount = mix.load();

    // Centre 2.5 ms, swept +/- 1.8 ms by the LFO at full depth.
    const float centreSamples = static_cast<float>(
        0.0025 * currentSampleRate);
    const float sweepSamples = static_cast<float>(
        0.0018 * currentSampleRate) * depthAmount;

    const double phaseIncrement =
        static_cast<double>(rateHz) / currentSampleRate;

    float* left = buffer.getWritePointer(0);
    float* right = channels > 1 ? buffer.getWritePointer(1)
                                : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float lfo = static_cast<float>(
            std::sin(2.0 * juce::MathConstants<double>::pi *
                     flangerPhase));

        const float delaySamples =
            centreSamples + lfo * sweepSamples;

        flangerPhase += phaseIncrement;
        if (flangerPhase >= 1.0)
            flangerPhase -= 1.0;

        const float inputLeft = left[i];
        const float delayedLeft =
            flangerDelayLeft.popSample(0, delaySamples);

        flangerDelayLeft.pushSample(
            0, inputLeft + delayedLeft * feedbackAmount);

        left[i] = inputLeft * (1.0f - mixAmount) +
                  delayedLeft * mixAmount;

        if (right != nullptr)
        {
            const float inputRight = right[i];
            const float delayedRight =
                flangerDelayRight.popSample(0, delaySamples);

            flangerDelayRight.pushSample(
                0, inputRight + delayedRight * feedbackAmount);

            right[i] = inputRight * (1.0f - mixAmount) +
                       delayedRight * mixAmount;
        }
    }
}
