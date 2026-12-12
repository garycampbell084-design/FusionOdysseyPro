#pragma once

#include <JuceHeader.h>

class Arrangement;

//==============================================================================
// FusionDAW - RenderEngine
//
// Offline audio-region renderer (Gary's spec, 2026-12-06): plays the
// arrangement's audio regions through a straight summing mix - timeline
// positioning, tempo conversion and source offsets - and writes the
// result as a stereo WAV or FLAC file via the ExportEngine.
//
// Not yet connected: MIDI instrument rendering, plugin effects,
// automation, master mixer processing, track-by-track stems.
//==============================================================================

class RenderEngine
{
public:
    RenderEngine();

    bool renderArrangement(
        const Arrangement& arrangement,
        double sampleRate,
        int bitDepth,
        const juce::File& destination
    );

    juce::String getLastError() const;

private:
    juce::String lastError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RenderEngine)
};
