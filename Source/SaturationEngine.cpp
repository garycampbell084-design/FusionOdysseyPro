#include "SaturationEngine.h"

#include <cmath>

SaturationEngine::SaturationEngine() = default;
SaturationEngine::~SaturationEngine() = default;

bool SaturationEngine::prepare(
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

void SaturationEngine::reset()
{
    toneStateLeft = 0.0f;
    toneStateRight = 0.0f;
}

void SaturationEngine::setMode(Mode newMode)
{
    mode.store(juce::jlimit(
        0, static_cast<int>(Mode::NumModes) - 1,
        static_cast<int>(newMode)));
}

SaturationEngine::Mode SaturationEngine::getMode() const
{
    return static_cast<Mode>(mode.load());
}

void SaturationEngine::setDrive(float decibels)
{
    driveDb.store(juce::jlimit(0.0f, 36.0f, decibels));
}

float SaturationEngine::getDrive() const
{
    return driveDb.load();
}

void SaturationEngine::setTone(float newTone)
{
    tone.store(juce::jlimit(0.0f, 1.0f, newTone));
}

float SaturationEngine::getTone() const
{
    return tone.load();
}

void SaturationEngine::setMix(float newMix)
{
    mix.store(juce::jlimit(0.0f, 1.0f, newMix));
}

float SaturationEngine::getMix() const
{
    return mix.load();
}

void SaturationEngine::setOutputLevel(float decibels)
{
    outputDb.store(juce::jlimit(-24.0f, 12.0f, decibels));
}

float SaturationEngine::getOutputLevel() const
{
    return outputDb.load();
}

void SaturationEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool SaturationEngine::isEnabled() const
{
    return enabled.load();
}

float SaturationEngine::shapeSample(Mode shapeMode, float sample)
{
    switch (shapeMode)
    {
        case Mode::Tape:
            return std::tanh(sample);

        case Mode::Tube:
            // Asymmetric curve: the x^2 term shifts positive and
            // negative halves differently, adding even harmonics.
            return std::tanh(sample + 0.25f * sample * sample);

        case Mode::Drive:
            return sample / (1.0f + std::abs(sample));

        case Mode::NumModes:
            break;
    }

    return sample;
}

void SaturationEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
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

    const Mode shapeMode = getMode();

    const float driveGain = juce::Decibels::decibelsToGain(
        driveDb.load());
    const float outputGain = juce::Decibels::decibelsToGain(
        outputDb.load());
    const float mixAmount = mix.load();

    // Tone maps 0..1 to a one-pole cutoff of roughly 1 - 20 kHz.
    const float toneCutoff = 1000.0f +
        tone.load() * 19000.0f;

    const float toneCoeff = static_cast<float>(
        1.0 - std::exp(-2.0 * juce::MathConstants<double>::pi *
                       juce::jmin(toneCutoff,
                                  static_cast<float>(
                                      currentSampleRate * 0.45)) /
                       currentSampleRate));

    for (int ch = 0; ch < channels; ++ch)
    {
        float& toneState = ch == 0 ? toneStateLeft : toneStateRight;
        float* data = buffer.getWritePointer(ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dry = data[i];

            float wet = shapeSample(shapeMode, dry * driveGain);

            toneState += toneCoeff * (wet - toneState);
            wet = toneState;

            data[i] = (dry * (1.0f - mixAmount) +
                       wet * mixAmount) * outputGain;
        }
    }
}
