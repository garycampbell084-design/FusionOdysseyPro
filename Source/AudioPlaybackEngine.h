#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>

class AudioPlaybackEngine
{
public:
    struct PlaybackClip
    {
        juce::String id;
        juce::File sourceFile;

        juce::AudioBuffer<float> audioData;

        double sourceSampleRate = 44100.0;
        double startTime = 0.0;
        double sourceOffset = 0.0;
        double duration = 0.0;

        // Core Integration: the mixer channel this clip renders
        // through in the integrated path (its timeline lane index).
        // The legacy processBlock() mix ignores it and sums every
        // clip, as before.
        int trackIndex = 0;

        std::atomic<float> gain { 1.0f };
        std::atomic<bool> muted { false };
    };

    AudioPlaybackEngine();
    ~AudioPlaybackEngine();

    bool initialize(
        double sampleRate,
        int maximumBlockSize,
        int outputChannels
    );

    void shutdown();

    bool addAudioClip(
        const juce::File& audioFile,
        double startTime,
        double sourceOffset,
        double duration,
        float gain = 1.0f,
        int trackIndex = 0
    );

    bool removeAudioClip(const juce::String& clipId);

    void clearClips();

    void setClipGain(
        const juce::String& clipId,
        float gain
    );

    void setClipMuted(
        const juce::String& clipId,
        bool muted
    );

    void setMasterGain(float gain);

    void setPlaybackPosition(double seconds);

    double getPlaybackPosition() const;

    void startPlayback();

    void stopPlayback();

    bool isPlaying() const;

    void processBlock(
        juce::AudioBuffer<float>& outputBuffer,
        int numberOfSamples
    );

    // Core Integration: renders ONLY the clips assigned to one
    // track (mixer channel) at the current playback position into
    // the buffer (the range is cleared first). No master gain is
    // applied - in the integrated path the master lives in
    // ProfessionalMixer and FusionAudioGraph - and the position
    // is NOT advanced: AudioEngine seeks this engine from
    // TransportController every block, so the transport stays the
    // single position authority. Renders regardless of this
    // engine's own playing flag; the caller (AudioEngine) only
    // calls it while the transport is playing.
    void renderTrack(
        juce::AudioBuffer<float>& outputBuffer,
        int numberOfSamples,
        int trackIndex
    );

    // Highest clip trackIndex + 1, or 0 when there are no clips.
    int getTrackCount() const;

    int getNumberOfClips() const;

    double getProjectDuration() const;

private:
    using ClipList =
        std::vector<std::shared_ptr<PlaybackClip>>;

    double currentSampleRate = 44100.0;

    int maximumBlockSize = 512;

    int outputChannelCount = 2;

    std::atomic<double> playbackPosition { 0.0 };

    std::atomic<float> masterGain { 1.0f };

    std::atomic<bool> playing { false };

    std::shared_ptr<const ClipList> clipSnapshot;

    juce::AudioFormatManager formatManager;

    juce::CriticalSection clipManagementLock;

    void publishClipSnapshot(
        const ClipList& updatedClips
    );

    // Shared clip renderer. trackFilter < 0 renders every clip
    // (the legacy mix); otherwise only clips on that track.
    // Assumes the destination range is already cleared and does
    // not apply master gain or advance the position.
    void renderClips(
        juce::AudioBuffer<float>& outputBuffer,
        int samples,
        int trackFilter
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        AudioPlaybackEngine
    )
};
