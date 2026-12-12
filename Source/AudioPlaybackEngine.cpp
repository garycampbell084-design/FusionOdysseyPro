#include "AudioPlaybackEngine.h"

#include <limits>
#include <cmath>

AudioPlaybackEngine::AudioPlaybackEngine()
{
    formatManager.registerBasicFormats();

    std::atomic_store(
        &clipSnapshot,
        std::make_shared<const ClipList>()
    );
}

AudioPlaybackEngine::~AudioPlaybackEngine()
{
    shutdown();
}

bool AudioPlaybackEngine::initialize(
    double sampleRate,
    int blockSize,
    int outputChannels)
{
    if (sampleRate <= 0.0 ||
        blockSize <= 0 ||
        outputChannels <= 0)
    {
        return false;
    }

    currentSampleRate = sampleRate;
    maximumBlockSize = blockSize;
    outputChannelCount = outputChannels;

    playbackPosition.store(0.0);
    playing.store(false);

    return true;
}

void AudioPlaybackEngine::shutdown()
{
    stopPlayback();
    clearClips();
}

bool AudioPlaybackEngine::addAudioClip(
    const juce::File& audioFile,
    double startTime,
    double sourceOffset,
    double duration,
    float gain,
    int trackIndex)
{
    if (!audioFile.existsAsFile() ||
        startTime < 0.0 ||
        sourceOffset < 0.0 ||
        duration <= 0.0)
    {
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(audioFile)
    );

    if (reader == nullptr ||
        reader->sampleRate <= 0.0 ||
        reader->lengthInSamples <= 0)
    {
        return false;
    }

    const double sourceRate = reader->sampleRate;

    const int64 sourceStart =
        static_cast<int64>(
            sourceOffset * sourceRate
        );

    if (sourceStart >= reader->lengthInSamples)
        return false;

    const int64 availableSamples =
        reader->lengthInSamples - sourceStart;

    const int64 requestedSamples =
        static_cast<int64>(
            std::ceil(duration * sourceRate)
        );

    const int64 samplesToRead =
        juce::jmin(
            availableSamples,
            requestedSamples
        );

    if (samplesToRead <= 0 ||
        samplesToRead > std::numeric_limits<int>::max())
    {
        return false;
    }

    const int channels =
        juce::jlimit(
            1,
            2,
            static_cast<int>(reader->numChannels)
        );

    auto clip = std::make_shared<PlaybackClip>();

    clip->id = juce::Uuid().toString();
    clip->sourceFile = audioFile;
    clip->sourceSampleRate = sourceRate;
    clip->startTime = startTime;
    clip->sourceOffset = sourceOffset;
    clip->duration =
        static_cast<double>(samplesToRead) / sourceRate;

    clip->gain.store(
        juce::jlimit(0.0f, 4.0f, gain)
    );

    clip->trackIndex = juce::jmax(0, trackIndex);

    clip->audioData.setSize(
        channels,
        static_cast<int>(samplesToRead)
    );

    clip->audioData.clear();

    const bool readOK = reader->read(
        &clip->audioData,
        0,
        static_cast<int>(samplesToRead),
        sourceStart,
        true,
        channels > 1
    );

    if (!readOK)
        return false;

    const juce::ScopedLock lock(clipManagementLock);

    auto current = std::atomic_load(&clipSnapshot);

    ClipList updated = *current;

    updated.push_back(std::move(clip));

    publishClipSnapshot(updated);

    return true;
}

bool AudioPlaybackEngine::removeAudioClip(
    const juce::String& clipId)
{
    const juce::ScopedLock lock(clipManagementLock);

    auto current = std::atomic_load(&clipSnapshot);

    ClipList updated;

    bool removed = false;

    for (const auto& clip : *current)
    {
        if (clip->id == clipId)
        {
            removed = true;
            continue;
        }

        updated.push_back(clip);
    }

    if (removed)
        publishClipSnapshot(updated);

    return removed;
}

void AudioPlaybackEngine::clearClips()
{
    const juce::ScopedLock lock(clipManagementLock);

    publishClipSnapshot(ClipList {});
}

void AudioPlaybackEngine::setClipGain(
    const juce::String& clipId,
    float gain)
{
    auto current = std::atomic_load(&clipSnapshot);

    for (const auto& clip : *current)
    {
        if (clip->id == clipId)
        {
            clip->gain.store(
                juce::jlimit(0.0f, 4.0f, gain)
            );

            return;
        }
    }
}

void AudioPlaybackEngine::setClipMuted(
    const juce::String& clipId,
    bool muted)
{
    auto current = std::atomic_load(&clipSnapshot);

    for (const auto& clip : *current)
    {
        if (clip->id == clipId)
        {
            clip->muted.store(muted);
            return;
        }
    }
}

void AudioPlaybackEngine::setMasterGain(float gain)
{
    masterGain.store(
        juce::jlimit(0.0f, 2.0f, gain)
    );
}

void AudioPlaybackEngine::setPlaybackPosition(double seconds)
{
    playbackPosition.store(
        juce::jmax(0.0, seconds)
    );
}

double AudioPlaybackEngine::getPlaybackPosition() const
{
    return playbackPosition.load();
}

void AudioPlaybackEngine::startPlayback()
{
    playing.store(true);
}

void AudioPlaybackEngine::stopPlayback()
{
    playing.store(false);
}

bool AudioPlaybackEngine::isPlaying() const
{
    return playing.load();
}

void AudioPlaybackEngine::processBlock(
    juce::AudioBuffer<float>& outputBuffer,
    int numberOfSamples)
{
    const int samples =
        juce::jmin(
            numberOfSamples,
            outputBuffer.getNumSamples()
        );

    if (samples <= 0)
        return;

    outputBuffer.clear(0, samples);

    if (!playing.load())
        return;

    if (currentSampleRate <= 0.0)
        return;

    renderClips(outputBuffer, samples, -1);

    outputBuffer.applyGain(
        0,
        samples,
        masterGain.load()
    );

    playbackPosition.store(
        playbackPosition.load() +
        static_cast<double>(samples) / currentSampleRate
    );
}

void AudioPlaybackEngine::renderTrack(
    juce::AudioBuffer<float>& outputBuffer,
    int numberOfSamples,
    int trackIndex)
{
    const int samples =
        juce::jmin(
            numberOfSamples,
            outputBuffer.getNumSamples()
        );

    if (samples <= 0)
        return;

    outputBuffer.clear(0, samples);

    if (currentSampleRate <= 0.0)
        return;

    renderClips(outputBuffer, samples, trackIndex);
}

int AudioPlaybackEngine::getTrackCount() const
{
    const auto clips = std::atomic_load(&clipSnapshot);

    int count = 0;

    for (const auto& clip : *clips)
        count = juce::jmax(count, clip->trackIndex + 1);

    return count;
}

void AudioPlaybackEngine::renderClips(
    juce::AudioBuffer<float>& outputBuffer,
    int samples,
    int trackFilter)
{
    const auto clipsForThisBlock =
        std::atomic_load(&clipSnapshot);

    const double blockStart =
        playbackPosition.load();

    const double sampleRate =
        currentSampleRate;

    for (const auto& clip : *clipsForThisBlock)
    {
        if (trackFilter >= 0 && clip->trackIndex != trackFilter)
            continue;

        if (clip->muted.load())
            continue;

        const double clipStart = clip->startTime;

        const double clipEnd =
            clipStart + clip->duration;

        const double blockEnd =
            blockStart +
            static_cast<double>(samples) / sampleRate;

        if (blockEnd <= clipStart ||
            blockStart >= clipEnd)
        {
            continue;
        }

        const float clipGain = clip->gain.load();

        const int sourceChannels =
            clip->audioData.getNumChannels();

        const int destinationChannels =
            outputBuffer.getNumChannels();

        if (sourceChannels <= 0 ||
            destinationChannels <= 0)
        {
            continue;
        }

        const double sourceRate =
            clip->sourceSampleRate;

        if (sourceRate <= 0.0)
            continue;

        for (int channel = 0;
             channel < destinationChannels;
             ++channel)
        {
            const int sourceChannel =
                juce::jmin(
                    channel,
                    sourceChannels - 1
                );

            float* destination =
                outputBuffer.getWritePointer(channel);

            const float* source =
                clip->audioData.getReadPointer(
                    sourceChannel
                );

            for (int i = 0; i < samples; ++i)
            {
                const double projectTime =
                    blockStart +
                    static_cast<double>(i) / sampleRate;

                if (projectTime < clipStart ||
                    projectTime >= clipEnd)
                {
                    continue;
                }

                const double clipTime =
                    projectTime - clipStart;

                const double sourcePosition =
                    clipTime * sourceRate;

                const int index =
                    static_cast<int>(sourcePosition);

                const double fraction =
                    sourcePosition - index;

                const int sourceLength =
                    clip->audioData.getNumSamples();

                if (index < 0 ||
                    index >= sourceLength)
                {
                    continue;
                }

                const int nextIndex =
                    juce::jmin(
                        index + 1,
                        sourceLength - 1
                    );

                const float first = source[index];
                const float second = source[nextIndex];

                const float interpolated =
                    first +
                    static_cast<float>(fraction) *
                    (second - first);

                destination[i] +=
                    interpolated * clipGain;
            }
        }
    }
}

int AudioPlaybackEngine::getNumberOfClips() const
{
    auto current = std::atomic_load(&clipSnapshot);

    return static_cast<int>(current->size());
}

double AudioPlaybackEngine::getProjectDuration() const
{
    auto current = std::atomic_load(&clipSnapshot);

    double duration = 0.0;

    for (const auto& clip : *current)
    {
        duration = juce::jmax(
            duration,
            clip->startTime + clip->duration
        );
    }

    return duration;
}

void AudioPlaybackEngine::publishClipSnapshot(
    const ClipList& updatedClips)
{
    std::atomic_store(
        &clipSnapshot,
        std::make_shared<const ClipList>(updatedClips)
    );
}
