#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <vector>

class MIDIPlaybackEngine
{
public:
    struct MIDIClip
    {
        juce::String id;
        juce::MidiMessageSequence sequence;

        double startBeat = 0.0;
        double lengthInBeats = 4.0;

        bool muted = false;
    };

    MIDIPlaybackEngine();
    ~MIDIPlaybackEngine();

    void prepare(double sampleRate, int maximumBlockSize);

    void setTempo(double bpm);

    double getTempo() const;

    void setPositionInBeats(double beats);

    double getPositionInBeats() const;

    bool addMIDIClip(
        const juce::MidiMessageSequence& sequence,
        double startBeat,
        double lengthInBeats
    );

    bool removeMIDIClip(const juce::String& clipId);

    void clearClips();

    void setClipMuted(
        const juce::String& clipId,
        bool muted
    );

    void startPlayback();

    void stopPlayback();

    bool isPlaying() const;

    void processBlock(
        juce::MidiBuffer& midiBuffer,
        int numberOfSamples
    );

    int getNumberOfClips() const;

private:
    struct ClipData
    {
        juce::String id;
        juce::MidiMessageSequence sequence;

        double startBeat = 0.0;
        double lengthInBeats = 4.0;

        bool muted = false;
    };

    std::vector<ClipData> clips;

    juce::CriticalSection clipLock;

    std::atomic<double> sampleRate { 44100.0 };

    std::atomic<double> tempo { 120.0 };

    std::atomic<double> positionInBeats { 0.0 };

    // Step 56: the emission cursor - the beat up to which clip
    // events have actually been emitted. processBlock advances
    // positionInBeats by the block length on EVERY block, even
    // when the clip lock is contended; the emission cursor only
    // advances when a gather succeeds. A contended block
    // therefore defers its events: the next uncontended block
    // gathers from the cursor, and events whose beat has already
    // passed are emitted at sample position 0 (late, never
    // dropped). setPositionInBeats (a seek) resets both.
    std::atomic<double> gatherStartBeat { 0.0 };

    std::atomic<bool> playing { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MIDIPlaybackEngine
    )
};
