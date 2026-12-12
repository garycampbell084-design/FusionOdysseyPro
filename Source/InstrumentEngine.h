#pragma once

#include <JuceHeader.h>
#include <memory>

class InstrumentEngine
{
public:
    InstrumentEngine();
    ~InstrumentEngine();

    void initialize(
        double sampleRate,
        int maximumBlockSize
    );

    bool loadInstrument(
        const juce::PluginDescription& description
    );

    void unloadInstrument();

    bool isInstrumentLoaded() const;

    juce::String getInstrumentName() const;

    juce::String getLastError() const;

    void prepareToPlay(
        double sampleRate,
        int maximumBlockSize
    );

    void processBlock(
        juce::AudioBuffer<float>& audioBuffer,
        juce::MidiBuffer& midiBuffer
    );

    void allNotesOff();

    void setInstrumentEnabled(bool enabled);

    bool isInstrumentEnabled() const;

    juce::AudioPluginFormatManager& getFormatManager();

    juce::KnownPluginList& getKnownPluginList();

private:
    juce::AudioPluginFormatManager formatManager;

    juce::KnownPluginList knownPlugins;

    std::unique_ptr<juce::AudioPluginInstance> instrument;

    double currentSampleRate = 44100.0;

    int currentBlockSize = 512;

    std::atomic<bool> enabled { true };

    juce::String lastError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        InstrumentEngine
    )
};
