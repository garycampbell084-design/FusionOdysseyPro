#pragma once

#include <JuceHeader.h>
#include <atomic>

#include "MIDIPlaybackEngine.h"
#include "ProductionEngines.h"   // MIDIRoutingEngine, AdvancedPianoRollEngine, VirtualInstrumentRack
#include "AdvancedProduction.h"  // DrumSequencer
#include "SamplerEngine.h"
#include "FusionSynth.h"
#include "InstrumentEngine.h"
#include "PianoRollEditor.h"

//==============================================================================
// FusionDAW - MIDIInstrumentIntegration (Step 48)
//
// One component that connects the MIDI side of the DAW:
//
//   PianoRollEditor / AdvancedPianoRollEngine notes
//       -> MIDIPlaybackEngine clips (beat-based sequences)
//       -> merged with live MIDI input and DrumSequencer output
//       -> MIDIRoutingEngine (channel map, transpose, velocity scale)
//       -> VirtualInstrumentRack, InstrumentEngine and SamplerEngine
//
// processBlock(audio, midiIn, midiOut):
//   - audio is REPLACED by the sum of the instrument and sampler
//     outputs for this block (each source renders into a scratch
//     buffer first, because the rack and the instrument engine clear
//     the buffer they are given when nothing is loaded).
//   - midiOut receives the routed MIDI (after transpose / channel /
//     velocity transforms) for external use.
//
// Timing accuracy, honestly:
//   - MIDIPlaybackEngine places clip events at exact sample
//     positions inside the block, DrumSequencer::generateMidi does
//     the same for pattern steps, and MIDIRoutingEngine preserves
//     sample positions.
//   - SamplerEngine starts every voice at the top of the block
//     regardless of the event's sample position - that is a property
//     of the existing sampler, documented here rather than hidden.
//   - The plugin instruments receive the whole block's MIDI at once,
//     which is JUCE's normal AudioProcessor contract; how sample-
//     accurately a given plugin renders internally is up to it.
//
// Drum position is tracked in beats inside this component and kept
// in step with the playback engine through setPositionInBeats().
//==============================================================================

class MIDIInstrumentIntegration
{
public:
    MIDIInstrumentIntegration();
    ~MIDIInstrumentIntegration();

    void prepare(double sampleRate, int maximumBlockSize);
    void releaseResources();

    //==========================================================================
    // Transport / tempo

    void setTempo(double bpm);
    double getTempo() const;

    void setPositionInBeats(double beats);
    double getPositionInBeats() const;

    void startPlayback();
    void stopPlayback();
    bool isPlaying() const;

    //==========================================================================
    // Sequence loading

    // Adds a beat-timestamped sequence as a playback clip.
    bool loadSequence(
        const juce::MidiMessageSequence& sequence,
        double startBeat,
        double lengthInBeats
    );

    // Builds the sequence from the Step 39 note engine and loads it.
    bool loadNotes(const AdvancedPianoRollEngine& noteEngine);

    // Builds the sequence from the piano roll editor component.
    bool loadNotes(const PianoRollEditor& editor);

    void clearSequences();

    //==========================================================================
    // Source enabling

    void setDrumsEnabled(bool enabled);
    bool isDrumsEnabled() const;

    void setSamplerEnabled(bool enabled);
    bool isSamplerEnabled() const;

    // Optional built-in synth (Step 54). Not owned: the caller
    // keeps the FusionSynth alive. When set, the synth is prepared
    // with the same settings as the other engines and its output
    // is summed into the mix exactly like the sampler's - it is
    // the sound source that works with no plugins and no samples.
    void setBuiltinSynth(FusionSynth* synth);
    FusionSynth* getBuiltinSynth() const;

    void setSynthEnabled(bool enabled);
    bool isSynthEnabled() const;

    //==========================================================================
    // Processing

    void processBlock(
        juce::AudioBuffer<float>& audio,
        const juce::MidiBuffer& midiIn,
        juce::MidiBuffer& midiOut
    );

    //==========================================================================
    // Engine access (routes, samples, instruments are configured
    // through the engines themselves)

    MIDIPlaybackEngine& getPlaybackEngine();
    MIDIRoutingEngine& getRoutingEngine();
    DrumSequencer& getDrumSequencer();
    SamplerEngine& getSamplerEngine();
    VirtualInstrumentRack& getInstrumentRack();
    InstrumentEngine& getInstrumentEngine();

private:
    MIDIPlaybackEngine playbackEngine;
    MIDIRoutingEngine routingEngine;
    DrumSequencer drumSequencer;
    SamplerEngine samplerEngine;
    FusionSynth* builtinSynth = nullptr;
    VirtualInstrumentRack instrumentRack;
    InstrumentEngine instrumentEngine;

    juce::MidiBuffer generatedMidi;
    juce::MidiBuffer drumMidi;
    juce::MidiBuffer combinedMidi;
    juce::MidiBuffer routedMidi;
    juce::MidiBuffer instrumentMidi;

    juce::AudioBuffer<float> scratchAudio;

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;

    double drumPositionBeats = 0.0;

    std::atomic<bool> drumsEnabled { true };
    std::atomic<bool> samplerEnabled { true };
    std::atomic<bool> synthEnabled { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MIDIInstrumentIntegration
    )
};
