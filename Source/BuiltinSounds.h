#pragma once

#include <JuceHeader.h>

#include "SamplerEngine.h"

//==============================================================================
// FusionDAW - BuiltinSounds (Step 54)
//
// A starter sound kit generated entirely in code - no audio files
// ship with the project and nothing is downloaded. generateKit()
// synthesizes seven one-shots and writes them as 44.1 kHz 16-bit
// WAV files:
//
//   Kick.wav       pitch-swept sine burst
//   Snare.wav      noise burst + 190 Hz body tone
//   HatClosed.wav  high-passed noise, short decay
//   HatOpen.wav    high-passed noise, long decay
//   Clap.wav       band-shaped noise bursts
//   BassNote.wav   melodic one-shot, A1 (MIDI 33)
//   KeysStab.wav   melodic one-shot, C major stab (root MIDI 60)
//
// loadKitIntoSampler() loads the five drum pieces into a
// SamplerEngine on the General MIDI drum map (kick 36, snare 38,
// clap 39, closed hat 42, open hat 46).
// loadMelodicsIntoSampler() loads the two melodic one-shots at
// their true root notes (bass 33, keys stab 60) - deliberately NOT
// 36, so the bass never shadows the kick on the drum map (the
// sampler always picks the sample whose root note is nearest).
//
// All noise is generated from a fixed-seed juce::Random, so the
// kit is bit-identical on every run and safe to test against.
//==============================================================================

class BuiltinSounds
{
public:
    static constexpr double kitSampleRate = 44100.0;

    BuiltinSounds();

    // File names of the seven kit pieces, in kit order.
    static juce::StringArray getKitFileNames();

    // Synthesizes the whole kit into the folder (created if
    // needed). Returns false with an explanation in error if any
    // file cannot be written.
    bool generateKit(const juce::File& folder, juce::String& error);

    // Loads the five drum pieces from the folder into the sampler
    // on the GM drum map. Returns how many pieces loaded (0-5).
    int loadKitIntoSampler(SamplerEngine& sampler,
                           const juce::File& folder);

    // Loads BassNote (root 33) and KeysStab (root 60). Returns how
    // many loaded (0-2).
    int loadMelodicsIntoSampler(SamplerEngine& sampler,
                                const juce::File& folder);

    juce::String getLastError() const;

private:
    juce::String lastError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BuiltinSounds)
};
