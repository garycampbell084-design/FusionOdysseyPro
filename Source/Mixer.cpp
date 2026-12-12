#include "Mixer.h"

Mixer::Mixer()
{
}

Mixer::~Mixer()
{
    reset();
}

// Add mixer channel
int Mixer::addChannel(const juce::String& name)
{
    auto channel = std::make_unique<MixerChannel>();

    channel->id = juce::Uuid();
    channel->name = name;

    channel->audioBuffer.setSize(2, currentBlockSize);

    channels.push_back(std::move(channel));

    return static_cast<int>(channels.size()) - 1;
}

// Remove mixer channel
bool Mixer::removeChannel(int channelIndex)
{
    if (channelIndex < 0 ||
        channelIndex >= static_cast<int>(channels.size()))
        return false;

    channels.erase(channels.begin() + channelIndex);

    return true;
}

// Get channel
MixerChannel* Mixer::getChannel(int channelIndex)
{
    if (channelIndex < 0 ||
        channelIndex >= static_cast<int>(channels.size()))
        return nullptr;

    return channels[static_cast<size_t>(channelIndex)].get();
}

const MixerChannel* Mixer::getChannel(int channelIndex) const
{
    if (channelIndex < 0 ||
        channelIndex >= static_cast<int>(channels.size()))
        return nullptr;

    return channels[static_cast<size_t>(channelIndex)].get();
}

// Number of channels
int Mixer::getNumChannels() const
{
    return static_cast<int>(channels.size());
}

// Volume
void Mixer::setVolume(int channelIndex, float volume)
{
    if (auto* channel = getChannel(channelIndex))
    {
        channel->volume = juce::jlimit(
            0.0f,
            2.0f,
            volume
        );
    }
}

// Pan
void Mixer::setPan(int channelIndex, float pan)
{
    if (auto* channel = getChannel(channelIndex))
    {
        channel->pan = juce::jlimit(
            -1.0f,
            1.0f,
            pan
        );
    }
}

// Mute
void Mixer::setMute(int channelIndex, bool muted)
{
    if (auto* channel = getChannel(channelIndex))
        channel->muted = muted;
}

// Solo
void Mixer::setSolo(int channelIndex, bool solo)
{
    if (auto* channel = getChannel(channelIndex))
        channel->solo = solo;
}

// Output bus assignment
void Mixer::setOutputBus(int channelIndex, int busIndex)
{
    if (auto* channel = getChannel(channelIndex))
    {
        channel->outputBus = juce::jmax(0, busIndex);
    }
}

// Check for solo channels
bool Mixer::hasSoloChannel() const
{
    for (const auto& channel : channels)
    {
        if (channel->solo)
            return true;
    }

    return false;
}

// Master volume
void Mixer::setMasterVolume(float volume)
{
    masterVolume = juce::jlimit(
        0.0f,
        2.0f,
        volume
    );
}

float Mixer::getMasterVolume() const
{
    return masterVolume;
}

// Prepare mixer buffers
void Mixer::prepareToPlay(
    double sampleRate,
    int maximumBlockSize,
    int numberOfChannels)
{
    currentSampleRate = sampleRate;
    currentBlockSize = maximumBlockSize;

    masterBuffer.setSize(
        numberOfChannels,
        maximumBlockSize
    );

    for (auto& channel : channels)
    {
        channel->audioBuffer.setSize(
            numberOfChannels,
            maximumBlockSize
        );
    }
}

// Process master audio buffer
void Mixer::processBlock(
    juce::AudioBuffer<float>& buffer)
{
    juce::ignoreUnused(currentSampleRate);

    const int samples = buffer.getNumSamples();

    buffer.applyGain(masterVolume);

    const bool soloExists = hasSoloChannel();

    // Apply channel mute and solo states to the
    // supplied master buffer.
    //
    // Actual channel summing and bus routing will
    // be implemented when track audio buffers
    // are connected to the mixer.

    if (soloExists)
    {
        // Track-specific solo processing is pending.
    }

    for (const auto& channel : channels)
    {
        if (channel->muted)
            continue;

        if (soloExists && !channel->solo)
            continue;

        juce::ignoreUnused(channel);
    }

    juce::ignoreUnused(samples);
}

// Reset mixer
void Mixer::reset()
{
    channels.clear();
    masterBuffer.setSize(0, 0);
}
