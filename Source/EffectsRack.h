#pragma once

#include <JuceHeader.h>
#include <atomic>

#include "GateEngine.h"
#include "SaturationEngine.h"
#include "EffectsEngine.h"
#include "ModulationEngine.h"
#include "LimiterEngine.h"

//==============================================================================
// FusionDAW - EffectsRack (Step 35)
//
// The channel/master effects rack: a fixed, professional signal
// order with a bypass switch per slot -
//
//   Gate -> Saturation -> Insert Chain -> Modulation -> Limiter
//
// The Insert Chain slot IS the existing EffectsEngine (the
// Step 24 chain manager holding EQ / compressor / reverb /
// delay / filter / plugin slots in user order). The rack does
// not duplicate it; it frames it with the dynamics and colour
// stages that belong before and after an insert chain, and puts
// the limiter where it belongs: last, protecting the output.
//
// Each slot has its own enable switch on the rack, independent
// of the engines' own enable flags. Parameters are set through
// the engine accessors. processBlock takes the same
// (audio, midi) pair as EffectsEngine, because the insert chain
// may host MIDI-receiving plugin effects.
//==============================================================================

class EffectsRack
{
public:
    enum class Slot
    {
        Gate = 0,
        Saturation,
        InsertChain,
        Modulation,
        Limiter,
        NumSlots
    };

    EffectsRack();
    ~EffectsRack();

    bool prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void releaseResources();

    void setSlotEnabled(Slot slot, bool enabled);
    bool isSlotEnabled(Slot slot) const;

    GateEngine& getGate();
    SaturationEngine& getSaturation();
    EffectsEngine& getInsertChain();
    ModulationEngine& getModulation();
    LimiterEngine& getLimiter();

    void processBlock(juce::AudioBuffer<float>& buffer,
                      juce::MidiBuffer& midiMessages);

private:
    GateEngine gate;
    SaturationEngine saturation;
    EffectsEngine insertChain;
    ModulationEngine modulation;
    LimiterEngine limiter;

    std::atomic<bool> slotEnabled[
        static_cast<int>(Slot::NumSlots)];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectsRack)
};
