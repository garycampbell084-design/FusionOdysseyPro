#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <memory>
#include <optional>
#include <vector>

class EffectsEngine
{
public:
    enum class EffectType
    {
        Equalizer,
        Compressor,
        Reverb,
        Delay,
        HighPassFilter,
        LowPassFilter,
        ThirdPartyPlugin
    };

    struct EffectInfo
    {
        juce::String id;
        juce::String name;
        EffectType type = EffectType::Equalizer;
        bool enabled = true;
        bool bypassed = false;

        // Completion Item 3: for ThirdPartyPlugin slots that
        // were loaded with a plugin description, the identity
        // the PluginSessionRestorer needs to recreate the plugin
        // after a project load. hasPluginDescription is false
        // for built-ins and for processors loaded without one -
        // those slots cannot be recreated and the restorer
        // reports them as missed rather than guessing.
        bool hasPluginDescription = false;
        juce::String pluginManufacturer;
        juce::String pluginFormat;
        juce::String pluginIdentifier;
        bool pluginIsInstrument = false;
    };

    EffectsEngine();
    ~EffectsEngine();

    void prepareToPlay(
        double sampleRate,
        int maximumBlockSize,
        int numberOfChannels
    );

    void releaseResources();

    bool addEffect(
        EffectType type,
        const juce::String& name
    );

    // Core Integration: loads an EXISTING processor into the
    // chain as a ThirdPartyPlugin slot. This is the slot
    // mechanism PluginHost-created processors (VST3/AU instances
    // from PluginHost::createPlugin, which returns
    // std::unique_ptr<juce::AudioPluginInstance>) enter a mixer
    // channel's insert chain through. The processor is configured
    // and prepared with the chain's current settings, then
    // published with the same copy-on-write snapshot as
    // addEffect(), so it is safe to call while playback runs.
    bool addProcessor(
        std::unique_ptr<juce::AudioProcessor> processor,
        const juce::String& name
    );

    // As above, also recording the plugin's description on the
    // slot so a project save can recreate the plugin on load
    // (Completion Item 3).
    bool addProcessor(
        std::unique_ptr<juce::AudioProcessor> processor,
        const juce::String& name,
        const std::optional<juce::PluginDescription>& description
    );

    // Completion Item 3: writes the named effect's processor
    // state (AudioProcessor::getStateInformation) into the
    // block. Returns false when the effect does not exist.
    // Message thread only - it may run while a block is in
    // flight, in which case the state is the processor's state
    // at whatever point its own implementation snapshots it.
    bool getEffectState(
        const juce::String& effectId,
        juce::MemoryBlock& state
    ) const;

    bool removeEffect(const juce::String& effectId);

    void clearEffects();

    void setEffectEnabled(
        const juce::String& effectId,
        bool enabled
    );

    void setEffectBypassed(
        const juce::String& effectId,
        bool bypassed
    );

    void processBlock(
        juce::AudioBuffer<float>& audioBuffer,
        juce::MidiBuffer& midiBuffer
    );

    std::vector<EffectInfo> getEffects() const;

    int getNumberOfEffects() const;

    double getSampleRate() const;

    juce::String getLastError() const;

private:
    // Step 56 thread-safety: the chain is published as an
    // immutable snapshot (std::shared_ptr<const ChainSnapshot>,
    // swapped with the atomic shared_ptr free functions - the
    // same pattern AudioPlaybackEngine uses for its clip list).
    // processBlock() loads the current snapshot once and never
    // takes a lock, so effects can be added, removed, enabled or
    // bypassed from the UI while playback runs: an edit publishes
    // a whole new chain, and a block already in flight finishes
    // with the snapshot it started with. Removed processors stay
    // alive until the last in-flight block lets go of them.
    //
    // editLock serialises EDITORS against each other only; the
    // audio thread never touches it.
    struct EffectSlot
    {
        EffectInfo info;

        std::unique_ptr<juce::AudioProcessor> processor;

        // The hosted plugin's identity, when the slot was
        // loaded with one (Completion Item 3).
        juce::PluginDescription pluginDescription;
        bool hasPluginDescription = false;

        // Live flags read by the audio thread; info.enabled /
        // info.bypassed mirror them for reporting.
        std::atomic<bool> enabled { true };
        std::atomic<bool> bypassed { false };
    };

    struct ChainSnapshot
    {
        std::vector<std::shared_ptr<EffectSlot>> slots;
    };

    mutable std::shared_ptr<const ChainSnapshot> chainSnapshot;

    juce::CriticalSection editLock;

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    juce::String lastError;

    std::unique_ptr<juce::AudioProcessor> createEffect(
        EffectType type
    );

    // Editor-side helpers; call with editLock held.
    std::shared_ptr<const ChainSnapshot> loadSnapshot() const;
    void publishEditedChain(
        std::vector<std::shared_ptr<EffectSlot>> slots);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectsEngine)
};
