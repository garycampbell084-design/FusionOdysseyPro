#include "MixerEngine.h"

#include <algorithm>
#include <cmath>

MixerEngine::MixerEngine() = default;

MixerEngine::~MixerEngine() = default;

bool MixerEngine::prepare(
    double sampleRate,
    int maximumBlockSize,
    int outputChannels)
{
    if (sampleRate <= 0.0 ||
        maximumBlockSize <= 0 ||
        outputChannels < 1 ||
        outputChannels > 2)
    {
        return false;
    }

    currentSampleRate = sampleRate;
    blockSize = maximumBlockSize;
    channelCount = outputChannels;

    masterBuffer.setSize(
        channelCount,
        blockSize
    );

    for (auto& buffer : busBuffers)
    {
        buffer.setSize(
            channelCount,
            blockSize
        );
    }

    reset();

    return true;
}

void MixerEngine::reset()
{
    masterBuffer.clear();

    for (auto& buffer : busBuffers)
        buffer.clear();

    masterPeak.store(0.0f);

    masterVolume.store(1.0f);

    for (auto& track : tracks)
    {
        track.volume.store(1.0f);
        track.pan.store(0.0f);
        track.muted.store(false);
        track.solo.store(false);
        track.outputBus.store(-1);

        for (auto& send : track.sends)
            send.store(0.0f);
    }

    for (auto& bus : buses)
    {
        bus.volume.store(1.0f);
        bus.muted.store(false);
    }

    soloActive.store(false);
}

void MixerEngine::setTrackVolume(int track, float volume)
{
    if (track < 0 || track >= maximumTracks)
        return;

    tracks[track].volume.store(
        juce::jlimit(0.0f, 2.0f, volume)
    );
}

void MixerEngine::setTrackPan(int track, float pan)
{
    if (track < 0 || track >= maximumTracks)
        return;

    tracks[track].pan.store(
        juce::jlimit(-1.0f, 1.0f, pan)
    );
}

void MixerEngine::setTrackMuted(int track, bool muted)
{
    if (track < 0 || track >= maximumTracks)
        return;

    tracks[track].muted.store(muted);
}

void MixerEngine::setTrackSolo(int track, bool solo)
{
    if (track < 0 || track >= maximumTracks)
        return;

    tracks[track].solo.store(solo);
    updateSoloState();
}

void MixerEngine::setTrackOutputBus(int track, int bus)
{
    if (track < 0 || track >= maximumTracks)
        return;

    if (bus < -1 || bus >= maximumBuses)
        return;

    tracks[track].outputBus.store(bus);
}

void MixerEngine::setSendLevel(
    int track,
    int bus,
    float level)
{
    if (track < 0 || track >= maximumTracks ||
        bus < 0 || bus >= maximumBuses)
        return;

    tracks[track].sends[bus].store(
        juce::jlimit(0.0f, 2.0f, level)
    );
}

void MixerEngine::setMasterVolume(float volume)
{
    masterVolume.store(
        juce::jlimit(0.0f, 2.0f, volume)
    );
}

void MixerEngine::setBusVolume(int bus, float volume)
{
    if (bus < 0 || bus >= maximumBuses)
        return;

    buses[bus].volume.store(
        juce::jlimit(0.0f, 2.0f, volume)
    );
}

void MixerEngine::setBusMuted(int bus, bool muted)
{
    if (bus < 0 || bus >= maximumBuses)
        return;

    buses[bus].muted.store(muted);
}

void MixerEngine::beginBlock(int numberOfSamples)
{
    const int samples =
        juce::jlimit(0, blockSize, numberOfSamples);

    masterBuffer.clear(0, samples);

    for (auto& buffer : busBuffers)
        buffer.clear(0, samples);
}

void MixerEngine::processTrack(
    int track,
    const juce::AudioBuffer<float>& input,
    int numberOfSamples)
{
    if (track < 0 || track >= maximumTracks)
        return;

    const int samples = juce::jmin(
        numberOfSamples,
        juce::jmin(
            blockSize,
            input.getNumSamples()
        )
    );

    if (samples <= 0 || input.getNumChannels() <= 0)
        return;

    auto& controls = tracks[track];

    if (controls.muted.load())
        return;

    if (soloActive.load() && !controls.solo.load())
        return;

    const float volume = controls.volume.load();
    const float pan = controls.pan.load();

    const float angle =
        (pan + 1.0f) *
        juce::MathConstants<float>::pi * 0.25f;

    const float leftGain =
        std::cos(angle) * 1.41421356f * volume;

    const float rightGain =
        std::sin(angle) * 1.41421356f * volume;

    const int destinationBus =
        controls.outputBus.load();

    for (int channel = 0; channel < channelCount; ++channel)
    {
        float* destination = nullptr;

        if (destinationBus >= 0)
        {
            destination =
                busBuffers[destinationBus].getWritePointer(channel);
        }
        else
        {
            destination = masterBuffer.getWritePointer(channel);
        }

        const int sourceChannel =
            input.getNumChannels() == 1
                ? 0
                : juce::jmin(
                    channel,
                    input.getNumChannels() - 1
                );

        const float* source =
            input.getReadPointer(sourceChannel);

        const float channelGain =
            channel == 0 ? leftGain :
            channel == 1 ? rightGain :
            volume;

        for (int i = 0; i < samples; ++i)
            destination[i] += source[i] * channelGain;
    }

    // Auxiliary sends are post-fader.
    for (int bus = 0; bus < maximumBuses; ++bus)
    {
        const float sendLevel =
            controls.sends[bus].load();

        if (sendLevel <= 0.0f)
            continue;

        for (int channel = 0; channel < channelCount; ++channel)
        {
            float* destination =
                busBuffers[bus].getWritePointer(channel);

            const int sourceChannel =
                input.getNumChannels() == 1
                    ? 0
                    : juce::jmin(
                        channel,
                        input.getNumChannels() - 1
                    );

            const float* source =
                input.getReadPointer(sourceChannel);

            const float channelGain =
                channel == 0 ? leftGain :
                channel == 1 ? rightGain :
                volume;

            for (int i = 0; i < samples; ++i)
            {
                destination[i] +=
                    source[i] * channelGain * sendLevel;
            }
        }
    }
}

void MixerEngine::processBus(
    int bus,
    const juce::AudioBuffer<float>& input,
    int numberOfSamples)
{
    if (bus < 0 || bus >= maximumBuses)
        return;

    if (buses[bus].muted.load())
        return;

    const int samples = juce::jmin(
        numberOfSamples,
        juce::jmin(
            blockSize,
            input.getNumSamples()
        )
    );

    if (samples <= 0 || input.getNumChannels() <= 0)
        return;

    for (int channel = 0; channel < channelCount; ++channel)
    {
        float* destination =
            busBuffers[bus].getWritePointer(channel);

        const int sourceChannel =
            input.getNumChannels() == 1
                ? 0
                : juce::jmin(
                    channel,
                    input.getNumChannels() - 1
                );

        const float* source =
            input.getReadPointer(sourceChannel);

        for (int i = 0; i < samples; ++i)
            destination[i] += source[i];
    }
}

void MixerEngine::finishBlock(
    juce::AudioBuffer<float>& output,
    int numberOfSamples)
{
    const int samples = juce::jmin(
        numberOfSamples,
        juce::jmin(
            blockSize,
            output.getNumSamples()
        )
    );

    if (samples <= 0)
        return;

    output.clear(0, samples);

    for (int bus = 0; bus < maximumBuses; ++bus)
    {
        if (buses[bus].muted.load())
            continue;

        const float busGain = buses[bus].volume.load();

        for (int channel = 0; channel < channelCount; ++channel)
        {
            float* destination =
                masterBuffer.getWritePointer(channel);

            const float* source =
                busBuffers[bus].getReadPointer(channel);

            for (int i = 0; i < samples; ++i)
                destination[i] += source[i] * busGain;
        }
    }

    const float masterGain = masterVolume.load();

    float peak = 0.0f;

    for (int channel = 0;
         channel < juce::jmin(channelCount, output.getNumChannels());
         ++channel)
    {
        const float* source =
            masterBuffer.getReadPointer(channel);

        float* destination =
            output.getWritePointer(channel);

        for (int i = 0; i < samples; ++i)
        {
            const float value = source[i] * masterGain;

            destination[i] = value;

            peak = juce::jmax(peak, std::abs(value));
        }
    }

    masterPeak.store(peak);
}

float MixerEngine::getTrackVolume(int track) const
{
    if (track < 0 || track >= maximumTracks)
        return 0.0f;

    return tracks[track].volume.load();
}

float MixerEngine::getTrackPan(int track) const
{
    if (track < 0 || track >= maximumTracks)
        return 0.0f;

    return tracks[track].pan.load();
}

bool MixerEngine::isTrackMuted(int track) const
{
    if (track < 0 || track >= maximumTracks)
        return false;

    return tracks[track].muted.load();
}

bool MixerEngine::isTrackSolo(int track) const
{
    if (track < 0 || track >= maximumTracks)
        return false;

    return tracks[track].solo.load();
}

bool MixerEngine::hasSoloTrack() const
{
    return soloActive.load();
}

float MixerEngine::getMasterVolume() const
{
    return masterVolume.load();
}

int MixerEngine::getTrackOutputBus(int track) const
{
    if (track < 0 || track >= maximumTracks)
        return -1;

    return tracks[track].outputBus.load();
}

float MixerEngine::getSendLevel(int track, int bus) const
{
    if (track < 0 || track >= maximumTracks ||
        bus < 0 || bus >= maximumBuses)
        return 0.0f;

    return tracks[track].sends[bus].load();
}

float MixerEngine::getMasterPeak() const
{
    return masterPeak.load();
}

void MixerEngine::updateSoloState()
{
    bool foundSolo = false;

    for (const auto& track : tracks)
    {
        if (track.solo.load())
        {
            foundSolo = true;
            break;
        }
    }

    soloActive.store(foundSolo);
}
