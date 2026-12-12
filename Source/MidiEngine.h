#pragma once

#include <JuceHeader.h>
#include <vector>

struct MIDINote
{
    int noteNumber = 60;
    int velocity = 100;
    int channel = 1;

    double startBeat = 0.0;
    double durationBeats = 1.0;
};

class MidiEngine
{
public:
    MidiEngine();

    void addNote(
        int noteNumber,
        int velocity,
        double startBeat,
        double durationBeats,
        int channel = 1
    );

    bool removeNote(int index);

    bool updateNote(
        int index,
        const MIDINote& updatedNote
    );

    void clearNotes();

    int getNumNotes() const;

    const MIDINote* getNote(int index) const;

    const std::vector<MIDINote>& getNotes() const;

    void setTempo(double bpm);

    double getTempo() const;

    void setLoopRange(
        double startBeat,
        double endBeat
    );

    void setLoopEnabled(bool enabled);

    bool isLoopEnabled() const;

    void generateMidiBlock(
        juce::MidiBuffer& midiBuffer,
        double blockStartBeat,
        int numSamples,
        double sampleRate
    ) const;

private:
    std::vector<MIDINote> notes;

    double tempo = 120.0;

    double loopStartBeat = 0.0;
    double loopEndBeat = 16.0;

    bool loopEnabled = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiEngine)
};
