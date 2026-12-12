#pragma once

#include <JuceHeader.h>

#include "Arrangement.h"
#include "RenderEngine.h"
#include "ExportEngine.h"
#include "LimiterEngine.h"

//==============================================================================
// FusionDAW - MasteringExportEngine (Step 52)
//
// Offline export built on the existing engines - nothing is faked:
//
//   - exportMix renders the Arrangement with RenderEngine to a
//     temporary WAV, reads it back, applies the master section and
//     writes the final file through ExportEngine (WAV or FLAC by
//     destination extension).
//   - exportStems renders each track's regions separately through
//     RenderEngine (unmastered, as stems should be) and reports the
//     files it created.
//   - exportMidiFile converts a beat-timestamped MidiMessageSequence
//     into a standard MIDI file: 480 ticks per quarter note, event
//     timestamps converted from beats to ticks, a tempo meta event
//     written from the supplied BPM.
//   - exportMP3 renders the mastered mix to a temporary WAV and
//     converts it with ffmpeg WHEN an ffmpeg executable is found on
//     the system PATH. When ffmpeg is not available it returns false
//     with a clear error - exactly like ExportEngine::exportMP3,
//     because JUCE has no built-in MP3 encoder.
//
// Master section: a gain stage followed by the LimiterEngine
// (Step 33) - a true lookahead limiter whose ceiling is the
// setCeilingDb() value. (Before Step 33 landed this was a gain
// stage plus a hard clamp; the limiter replaced the clamp.)
//==============================================================================

class MasteringExportEngine
{
public:
    MasteringExportEngine();

    //==========================================================================
    // Master section

    void setMasterGainDb(double gainDb);
    double getMasterGainDb() const;

    void setCeilingDb(double ceilingDb);
    double getCeilingDb() const;

    // Applies master gain, then runs the lookahead limiter with
    // its ceiling set from setCeilingDb(), in place. Uses the
    // sample rate of the most recent render (48000 until then).
    void applyMasterSection(juce::AudioBuffer<float>& buffer);

    //==========================================================================
    // Exports

    bool exportMix(
        const Arrangement& arrangement,
        const juce::File& destination,
        double sampleRate = 48000.0,
        int bitDepth = 24
    );

    bool exportStems(
        const Arrangement& arrangement,
        const juce::File& outputDirectory,
        juce::StringArray& createdFiles,
        double sampleRate = 48000.0,
        int bitDepth = 24
    );

    bool exportMidiFile(
        const juce::MidiMessageSequence& beatSequence,
        double tempoBpm,
        const juce::File& destination
    );

    bool exportMP3(
        const Arrangement& arrangement,
        const juce::File& destination,
        double sampleRate = 48000.0
    );

    juce::String getLastError() const;

private:
    RenderEngine renderEngine;
    ExportEngine exportEngine;
    LimiterEngine limiter;

    double masterGainDb = 0.0;
    double ceilingDb = -0.3;
    double limiterSampleRate = 48000.0;

    juce::String lastError;

    bool renderToBuffer(
        const Arrangement& arrangement,
        double sampleRate,
        juce::AudioBuffer<float>& resultBuffer,
        double& resultSampleRate
    );

    juce::String findFFmpeg() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MasteringExportEngine
    )
};
