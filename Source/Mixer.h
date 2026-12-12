#pragma once

#include <JuceHeader.h>
#include <vector>
#include <memory>

struct MixerChannel
{
    juce::Uuid id;
    juce::String name;

    float volume = 1.0f;
    float pan = 0.0f;

    bool muted = false;
    bool solo = false;

    int outputBus = 0;

    juce::AudioBuffer<float> audioBuffer;
};

class Mixer
{
public:
    Mixer();
    ~Mixer();

    int addChannel(const juce::String& name);

    bool removeChannel(int channelIndex);

    MixerChannel* getChannel(int channelIndex);

    const MixerChannel* getChannel(int channelIndex) const;

    int getNumChannels() const;

    void setVolume(int channelIndex, float volume);

    void setPan(int channelIndex, float pan);

    void setMute(int channelIndex, bool muted);

    void setSolo(int channelIndex, bool solo);

    void setOutputBus(int channelIndex, int busIndex);

    bool hasSoloChannel() const;

    void setMasterVolume(float volume);

    float getMasterVolume() const;

    void prepareToPlay(
        double sampleRate,
        int maximumBlockSize,
        int numberOfChannels
    );

    void processBlock(juce::AudioBuffer<float>& buffer);

    void reset();

private:
    std::vector<std::unique_ptr<MixerChannel>> channels;

    juce::AudioBuffer<float> masterBuffer;

    float masterVolume = 1.0f;

    double currentSampleRate = 44100.0;

    int currentBlockSize = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Mixer)
};
