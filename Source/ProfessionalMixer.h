#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "MixerEngine.h"
#include "EffectsEngine.h"
#include "ProductionEngines.h" // AudioRoutingEngine

//==============================================================================
// FusionDAW - ProfessionalMixer (Step 47)
//
// The connected mixer. It does not re-implement any DSP: it wires the
// existing engines into one signal path.
//
// Per block, for each channel:
//   1. The channel's insert chain (an EffectsEngine holding the
//      built-in EQ / compressor / reverb / delay / filter processors)
//      processes the channel audio in place.
//   2. MixerEngine::processTrack applies gain, constant-power pan,
//      mute and solo, and sums the channel into the master (or into
//      one of MixerEngine's own output buses).
//   3. Post-fader sends copy the processed channel audio, scaled by
//      the send level, into AudioRoutingEngine buses via addToBus.
//
// finishBlock then writes the MixerEngine master into the output and
// adds the AudioRoutingEngine bus returns (each with its own bus
// gain / mute) on top.
//
// Notes:
//  - MixerEngine's own internal send knobs are deliberately not used
//    here; sends live in the routing layer so returns are summed by
//    AudioRoutingEngine::finishBlock with per-bus gain and mute.
//  - EffectsEngine publishes its chain as an atomic snapshot
//    (Step 56), so inserts can be added, removed or bypassed from
//    the message thread while playback runs; the audio thread
//    never locks.
//  - All channel parameters are the underlying engines' atomics, so
//    they are safe to change from the message thread while audio runs.
//==============================================================================

class ProfessionalMixer
{
public:
    static constexpr int maximumChannels = 32;
    static constexpr int maximumSendBuses =
        AudioRoutingEngine::maximumBuses;

    ProfessionalMixer();
    ~ProfessionalMixer();

    bool prepare(
        double sampleRate,
        int maximumBlockSize,
        int numberOfChannels = 2
    );

    void releaseResources();

    //==========================================================================
    // Channel controls (forwarded to MixerEngine)

    void setChannelVolume(int channel, float volume);
    float getChannelVolume(int channel) const;

    void setChannelPan(int channel, float pan);
    float getChannelPan(int channel) const;

    void setChannelMuted(int channel, bool muted);
    bool isChannelMuted(int channel) const;

    void setChannelSolo(int channel, bool solo);
    bool isChannelSolo(int channel) const;

    //==========================================================================
    // Insert chain (the channel's EffectsEngine)

    bool addChannelEffect(
        int channel,
        EffectsEngine::EffectType type,
        const juce::String& name = {}
    );

    // Core Integration: loads an existing processor (typically a
    // PluginHost::createPlugin result) into the channel's insert
    // chain via EffectsEngine::addProcessor.
    bool addChannelPlugin(
        int channel,
        std::unique_ptr<juce::AudioProcessor> processor,
        const juce::String& name = {}
    );

    // Completion Item 3: as above, also recording the plugin's
    // description on the slot so the PluginSessionRestorer can
    // recreate it after a project load.
    bool addChannelPlugin(
        int channel,
        std::unique_ptr<juce::AudioProcessor> processor,
        const juce::String& name,
        const juce::PluginDescription& description
    );

    bool removeChannelEffect(
        int channel,
        const juce::String& effectId
    );

    // Completion Item 3: empties the channel's insert chain (a
    // project load rebuilds every chain from the saved state).
    void clearChannelEffects(int channel);

    void setChannelEffectBypassed(
        int channel,
        const juce::String& effectId,
        bool bypassed
    );

    void setChannelEffectEnabled(
        int channel,
        const juce::String& effectId,
        bool enabled
    );

    // Completion Item 3: the named effect's processor state, for
    // the PluginSessionRestorer's project capture.
    bool getChannelEffectState(
        int channel,
        const juce::String& effectId,
        juce::MemoryBlock& state
    ) const;

    std::vector<EffectsEngine::EffectInfo>
        getChannelEffects(int channel) const;

    int getChannelEffectCount(int channel) const;

    //==========================================================================
    // Sends and bus returns (AudioRoutingEngine)

    void setSendLevel(int channel, int bus, float level);
    float getSendLevel(int channel, int bus) const;

    void setBusVolume(int bus, float volume);
    void setBusMuted(int bus, bool muted);

    //==========================================================================
    // Master section (MixerEngine master)

    void setMasterVolume(float volume);
    float getMasterVolume() const;

    float getMasterPeak() const;

    //==========================================================================
    // Processing. Mirrors the MixerEngine begin/process/finish pattern.

    void beginBlock(int numberOfSamples);

    // Runs the channel's insert chain in place, sums the channel into
    // the mix and feeds every active send bus.
    void processChannel(
        int channel,
        juce::AudioBuffer<float>& channelAudio,
        int numberOfSamples
    );

    // Writes the finished mix (master + bus returns) into output.
    void finishBlock(
        juce::AudioBuffer<float>& output,
        int numberOfSamples
    );

    juce::String getLastError() const;

    // Core Integration: the underlying MixerEngine, exposed so
    // ProjectManager can save and restore the live mixer's state
    // (it persists a MixerEngine&) and so the live window and
    // tests can verify channel state on the real engine.
    MixerEngine& getMixerEngine();
    const MixerEngine& getMixerEngine() const;

private:
    MixerEngine mixerEngine;
    AudioRoutingEngine routingEngine;

    std::array<
        std::unique_ptr<EffectsEngine>,
        maximumChannels
    > insertChains;

    std::array<
        std::array<std::atomic<float>, maximumSendBuses>,
        maximumChannels
    > sendLevels;

    juce::AudioBuffer<float> sendScratch;
    juce::AudioBuffer<float> returnsBuffer;
    juce::MidiBuffer emptyMidi;

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    juce::String lastError;

    bool isValidChannel(int channel) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ProfessionalMixer
    )
};
