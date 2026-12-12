#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>

#include "ProductionEngines.h" // AutomationEngine

class ProfessionalMixer;

//==============================================================================
// FusionDAW - AutomationDriver (Core Integration, item A)
//
// Connects AutomationEngine lanes to the live mixer. A lane is
// BOUND to a ProfessionalMixer channel: binding copies the lane
// (parameter + points) into the driver, so evaluation during
// playback never touches AutomationEngine's non-thread-safe lane
// storage. Editing a lane in the AutomationEngine therefore
// requires a rebind before playback hears the change - bind on
// the message thread, evaluate on the audio thread.
//
// applyAtTime() is called once per audio block by AudioEngine
// with the TransportController position (the single clock,
// item B) and writes the evaluated values straight into the
// channel's MixerEngine atomics via ProfessionalMixer. While a
// lane is bound and playing, the lane OWNS that channel
// parameter (classic Read mode): strip moves are overwritten by
// the next block's evaluation.
//
// Supported parameters: Volume, Pan, Mute - the lanes that map
// onto mixer channel parameters today.
//
// NOT supported, honestly: Parameter::PluginParameter and the
// effect-parameter lanes (Cutoff, Resonance, ReverbWet,
// DelayWet). EffectsEngine exposes no parameter accessors for
// its slots - there is no binding target a lane could resolve
// to - so bindLane() refuses those lanes with
// BindResult::UnsupportedParameter rather than pretending to
// automate them. When EffectsEngine gains parameter access,
// those lanes bind through this same mechanism.
//==============================================================================

class AutomationDriver
{
public:
    enum class BindResult
    {
        Bound,
        LaneNotFound,
        LaneDisabled,
        UnsupportedParameter
    };

    AutomationDriver() = default;

    void setMixer(ProfessionalMixer* mixerToDrive);

    // Copies the named lane out of the engine and binds it to a
    // mixer channel. Safe to call on the message thread while
    // playback runs (the audio thread only reads the published
    // binding snapshot).
    BindResult bindLane(
        AutomationEngine& engine,
        const juce::String& laneId,
        int channel
    );

    void clearBindings();

    int getBindingCount() const;

    // Evaluates every bound lane at the given transport position
    // (seconds) and applies the values to the mixer. Audio-thread
    // safe: bindings are an immutable snapshot swapped under a
    // lock the audio thread only try-reads via atomic shared_ptr.
    void applyAtTime(double positionSeconds);

private:
    struct Binding
    {
        int channel = 0;
        AutomationEngine::Parameter parameter =
            AutomationEngine::Parameter::Volume;
        std::vector<AutomationEngine::Point> points; // sorted
    };

    struct BindingSnapshot
    {
        std::vector<Binding> bindings;
    };

    std::atomic<ProfessionalMixer*> mixer { nullptr };

    std::shared_ptr<const BindingSnapshot> snapshot =
        std::make_shared<const BindingSnapshot>();

    juce::CriticalSection editLock;

    static float evaluate(
        const Binding& binding,
        double positionSeconds
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutomationDriver)
};
