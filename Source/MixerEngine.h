#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class MixerEngine
{
public:
    static constexpr int maximumTracks = 64;
    static constexpr int maximumBuses = 8;

    struct ChannelSettings
    {
        float volume = 1.0f;
        float pan = 0.0f;
        bool muted = false;
        bool solo = false;
        int outputBus = -1;
        float sendLevels[maximumBuses] {};
    };

    MixerEngine();
    ~MixerEngine();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int outputChannels = 2
    );

    void reset();

    void setTrackVolume(int track, float volume);
    void setTrackPan(int track, float pan);
    void setTrackMuted(int track, bool muted);
    void setTrackSolo(int track, bool solo);
    void setTrackOutputBus(int track, int bus);

    void setSendLevel(
        int track,
        int bus,
        float level
    );

    void setMasterVolume(float volume);

    void setBusVolume(int bus, float volume);
    void setBusMuted(int bus, bool muted);

    void beginBlock(int numberOfSamples);

    void processTrack(
        int track,
        const juce::AudioBuffer<float>& input,
        int numberOfSamples
    );

    void processBus(
        int bus,
        const juce::AudioBuffer<float>& input,
        int numberOfSamples
    );

    void finishBlock(
        juce::AudioBuffer<float>& output,
        int numberOfSamples
    );

    float getTrackVolume(int track) const;
    float getTrackPan(int track) const;
    bool isTrackMuted(int track) const;
    bool isTrackSolo(int track) const;

    // Read-back getters added for Step 50 (ProjectManager save/load
    // round-trip). These only read the existing atomic controls.
    float getMasterVolume() const;
    int getTrackOutputBus(int track) const;
    float getSendLevel(int track, int bus) const;

    bool hasSoloTrack() const;

    float getMasterPeak() const;

private:
    struct TrackControls
    {
        std::atomic<float> volume { 1.0f };
        std::atomic<float> pan { 0.0f };
        std::atomic<bool> muted { false };
        std::atomic<bool> solo { false };
        std::atomic<int> outputBus { -1 };

        std::array<std::atomic<float>, maximumBuses> sends;
    };

    struct BusControls
    {
        std::atomic<float> volume { 1.0f };
        std::atomic<bool> muted { false };
    };

    std::array<TrackControls, maximumTracks> tracks;
    std::array<BusControls, maximumBuses> buses;

    juce::AudioBuffer<float> masterBuffer;

    std::array<juce::AudioBuffer<float>, maximumBuses> busBuffers;

    std::atomic<float> masterVolume { 1.0f };
    std::atomic<float> masterPeak { 0.0f };

    std::atomic<bool> soloActive { false };

    double currentSampleRate = 44100.0;
    int blockSize = 512;
    int channelCount = 2;

    void updateSoloState();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerEngine)
};
