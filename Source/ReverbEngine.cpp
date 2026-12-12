#include "ReverbEngine.h"

#include <cmath>

ReverbEngine::ReverbEngine() = default;

ReverbEngine::~ReverbEngine() = default;

bool ReverbEngine::prepare(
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

    reverb.prepare(spec);
    preDelayLine.prepare(spec);

    dryBuffer.setSize(
        channelCount,
        maximumBlockSize
    );

    reset();
    updateReverbParameters();

    return true;
}

void ReverbEngine::reset()
{
    reverb.reset();
    preDelayLine.reset();
    dryBuffer.clear();

    appliedRoomSize = -1.0f;
    appliedDamping = -1.0f;
    appliedWidth = -1.0f;
    appliedPreDelay = -1.0f;
}

void ReverbEngine::setRoomSize(float value)
{
    roomSize.store(
        juce::jlimit(0.0f, 1.0f, value)
    );
}

void ReverbEngine::setDecayTime(float seconds)
{
    decayTime.store(
        juce::jlimit(0.1f, 10.0f, seconds)
    );

    // Approximate mapping to JUCE's room-size parameter.
    const float mappedRoomSize =
        juce::jlimit(0.1f, 0.95f, seconds / 10.0f);

    roomSize.store(mappedRoomSize);
}

void ReverbEngine::setDamping(float value)
{
    damping.store(
        juce::jlimit(0.0f, 1.0f, value)
    );
}

void ReverbEngine::setPreDelay(float milliseconds)
{
    preDelayMs.store(
        juce::jlimit(0.0f, 250.0f, milliseconds)
    );
}

void ReverbEngine::setStereoWidth(float value)
{
    stereoWidth.store(
        juce::jlimit(0.0f, 1.0f, value)
    );
}

void ReverbEngine::setWetDry(float value)
{
    wetDry.store(
        juce::jlimit(0.0f, 1.0f, value)
    );
}

void ReverbEngine::setOutputLevel(float decibels)
{
    outputLevelDb.store(
        juce::jlimit(-24.0f, 12.0f, decibels)
    );
}

void ReverbEngine::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool ReverbEngine::isEnabled() const
{
    return enabled.load();
}

float ReverbEngine::getRoomSize() const
{
    return roomSize.load();
}

float ReverbEngine::getDecayTime() const
{
    return decayTime.load();
}

float ReverbEngine::getDamping() const
{
    return damping.load();
}

float ReverbEngine::getPreDelay() const
{
    return preDelayMs.load();
}

float ReverbEngine::getStereoWidth() const
{
    return stereoWidth.load();
}

float ReverbEngine::getWetDry() const
{
    return wetDry.load();
}

float ReverbEngine::getOutputLevel() const
{
    return outputLevelDb.load();
}

void ReverbEngine::updateReverbParameters()
{
    const float newRoomSize = roomSize.load();
    const float newDamping = damping.load();
    const float newWidth = stereoWidth.load();
    const float newPreDelay = preDelayMs.load();

    if (newRoomSize != appliedRoomSize ||
        newDamping != appliedDamping ||
        newWidth != appliedWidth)
    {
        juce::dsp::Reverb::Parameters parameters;

        parameters.roomSize = newRoomSize;
        parameters.damping = newDamping;

        // The final wet/dry blend is handled separately below.
        parameters.wetLevel = 1.0f;
        parameters.dryLevel = 0.0f;
        parameters.width = newWidth;
        parameters.freezeMode = 0.0f;

        reverb.setParameters(parameters);

        appliedRoomSize = newRoomSize;
        appliedDamping = newDamping;
        appliedWidth = newWidth;
    }

    if (newPreDelay != appliedPreDelay)
    {
        const float delaySamples =
            newPreDelay *
            static_cast<float>(currentSampleRate) /
            1000.0f;

        preDelayLine.setDelay(
            juce::jlimit(
                0.0f,
                static_cast<float>(maximumPreDelaySamples - 1),
                delaySamples
            )
        );

        appliedPreDelay = newPreDelay;
    }
}

void ReverbEngine::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    if (!enabled.load() ||
        buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
    {
        return;
    }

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

    updateReverbParameters();

    // Preserve the original signal.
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

    // Feed the pre-delayed signal into the reverb.
    for (int channel = 0; channel < channels; ++channel)
    {
        float* data = buffer.getWritePointer(channel);

        for (int sample = 0; sample < samples; ++sample)
        {
            const float input = data[sample];

            const float delayed =
                preDelayLine.popSample(channel);

            preDelayLine.pushSample(channel, input);

            data[sample] = delayed;
        }
    }

    juce::dsp::AudioBlock<float> block(buffer);

    juce::dsp::ProcessContextReplacing<float> context(block);

    reverb.process(context);

    // Blend the processed signal with the original.
    const float mix = wetDry.load();

    const float dryGain = 1.0f - mix;

    const float wetGain = mix;

    const float outputGain =
        juce::Decibels::decibelsToGain(outputLevelDb.load());

    for (int channel = 0; channel < channels; ++channel)
    {
        float* wet = buffer.getWritePointer(channel);

        const float* dry =
            dryBuffer.getReadPointer(channel);

        for (int sample = 0; sample < samples; ++sample)
        {
            wet[sample] =
                (dry[sample] * dryGain +
                 wet[sample] * wetGain) * outputGain;
        }
    }
}
