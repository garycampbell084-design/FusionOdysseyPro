#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>

class SamplerEngine
{
public:
    struct SampleInfo
    {
        juce::String id;
        juce::String name;
        juce::File file;
        double sampleRate = 44100.0;
        double durationSeconds = 0.0;
        int rootNote = 60;
        float volume = 1.0f;
        bool looping = false;
    };

    SamplerEngine();
    ~SamplerEngine();

    void prepare(double sampleRate, int maximumBlockSize,
                 int outputChannels);

    void releaseResources();

    bool loadSample(const juce::File& file, int rootNote = 60);
    bool removeSample(const juce::String& sampleId);
    void clearSamples();

    void noteOn(int midiNote, float velocity);
    void noteOff(int midiNote);

    void processBlock(juce::AudioBuffer<float>& output,
                      const juce::MidiBuffer& midi);

    bool setSampleVolume(const juce::String& sampleId, float volume);
    bool setSampleRootNote(const juce::String& sampleId, int rootNote);
    bool setSampleLooping(const juce::String& sampleId, bool looping);

    void setMasterVolume(float volume);
    void setPitchBend(float semitones);

    int getSampleCount() const;
    std::vector<SampleInfo> getSamples() const;
    juce::String getLastError() const;

private:
    struct Sample
    {
        SampleInfo info;
        juce::AudioBuffer<float> audio;
    };

    struct Voice
    {
        int sampleIndex = -1;
        int midiNote = -1;
        double position = 0.0;
        double playbackRate = 1.0;
        float velocity = 0.0f;
        bool active = false;
        bool releasing = false;
        float releaseGain = 1.0f;
    };

    static constexpr int maximumVoices = 64;

    std::vector<std::shared_ptr<Sample>> samples;
    std::vector<Voice> voices;

    juce::AudioFormatManager formatManager;
    juce::CriticalSection sampleLock;

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int outputChannelCount = 2;

    std::atomic<float> masterVolume { 1.0f };
    std::atomic<float> pitchBend { 0.0f };

    juce::String lastError;

    int findSampleForNote(int midiNote) const;
    void startVoice(int midiNote, float velocity);
    void stopVoice(int midiNote);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SamplerEngine)
};
