#include "MidiEngine.h"

MidiEngine::MidiEngine()
{
}

// Add MIDI note
void MidiEngine::addNote(
    int noteNumber,
    int velocity,
    double startBeat,
    double durationBeats,
    int channel)
{
    MIDINote note;

    note.noteNumber = juce::jlimit(0, 127, noteNumber);
    note.velocity = juce::jlimit(1, 127, velocity);
    note.channel = juce::jlimit(1, 16, channel);

    note.startBeat = juce::jmax(0.0, startBeat);
    note.durationBeats = juce::jmax(0.01, durationBeats);

    notes.push_back(note);
}

// Remove MIDI note
bool MidiEngine::removeNote(int index)
{
    if (index < 0 ||
        index >= static_cast<int>(notes.size()))
        return false;

    notes.erase(notes.begin() + index);

    return true;
}

// Update MIDI note
bool MidiEngine::updateNote(
    int index,
    const MIDINote& updatedNote)
{
    if (index < 0 ||
        index >= static_cast<int>(notes.size()))
        return false;

    MIDINote note = updatedNote;

    note.noteNumber = juce::jlimit(0, 127, note.noteNumber);
    note.velocity = juce::jlimit(1, 127, note.velocity);
    note.channel = juce::jlimit(1, 16, note.channel);

    note.startBeat = juce::jmax(0.0, note.startBeat);
    note.durationBeats = juce::jmax(0.01, note.durationBeats);

    notes[static_cast<size_t>(index)] = note;

    return true;
}

// Clear MIDI notes
void MidiEngine::clearNotes()
{
    notes.clear();
}

// Number of notes
int MidiEngine::getNumNotes() const
{
    return static_cast<int>(notes.size());
}

// Get note
const MIDINote* MidiEngine::getNote(int index) const
{
    if (index < 0 ||
        index >= static_cast<int>(notes.size()))
        return nullptr;

    return &notes[static_cast<size_t>(index)];
}

// Get all notes
const std::vector<MIDINote>& MidiEngine::getNotes() const
{
    return notes;
}

// Set tempo
void MidiEngine::setTempo(double bpm)
{
    tempo = juce::jlimit(20.0, 300.0, bpm);
}

// Get tempo
double MidiEngine::getTempo() const
{
    return tempo;
}

// Set loop range
void MidiEngine::setLoopRange(
    double startBeat,
    double endBeat)
{
    if (endBeat <= startBeat)
        return;

    loopStartBeat = juce::jmax(0.0, startBeat);
    loopEndBeat = endBeat;
}

// Enable or disable looping
void MidiEngine::setLoopEnabled(bool enabled)
{
    loopEnabled = enabled;
}

bool MidiEngine::isLoopEnabled() const
{
    return loopEnabled;
}

// Convert MIDI events into the current audio block
void MidiEngine::generateMidiBlock(
    juce::MidiBuffer& midiBuffer,
    double blockStartBeat,
    int numSamples,
    double sampleRate) const
{
    midiBuffer.clear();

    if (sampleRate <= 0.0 ||
        numSamples <= 0 ||
        tempo <= 0.0)
        return;

    const double beatsPerSecond = tempo / 60.0;

    const double blockDurationBeats =
        (static_cast<double>(numSamples) / sampleRate)
        * beatsPerSecond;

    const double blockEndBeat =
        blockStartBeat + blockDurationBeats;

    const double samplesPerBeat =
        sampleRate / beatsPerSecond;

    for (const auto& note : notes)
    {
        const double noteStart = note.startBeat;
        const double noteEnd =
            note.startBeat + note.durationBeats;

        // Add note-on if it falls inside this block.
        if (noteStart >= blockStartBeat &&
            noteStart < blockEndBeat)
        {
            const int samplePosition =
                static_cast<int>(
                    std::round(
                        (noteStart - blockStartBeat)
                        * samplesPerBeat
                    )
                );

            midiBuffer.addEvent(
                juce::MidiMessage::noteOn(
                    note.channel,
                    note.noteNumber,
                    static_cast<juce::uint8>(note.velocity)
                ),
                juce::jlimit(0, numSamples - 1, samplePosition)
            );
        }

        // Add note-off if it falls inside this block.
        if (noteEnd >= blockStartBeat &&
            noteEnd < blockEndBeat)
        {
            const int samplePosition =
                static_cast<int>(
                    std::round(
                        (noteEnd - blockStartBeat)
                        * samplesPerBeat
                    )
                );

            midiBuffer.addEvent(
                juce::MidiMessage::noteOff(
                    note.channel,
                    note.noteNumber
                ),
                juce::jlimit(0, numSamples - 1, samplePosition)
            );
        }
    }
}
