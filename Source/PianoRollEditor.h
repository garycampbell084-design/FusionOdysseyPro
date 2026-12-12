#pragma once

#include <JuceHeader.h>
#include <vector>
#include <functional>

class PianoRollEditor : public juce::Component
{
public:
    struct Note
    {
        int id = 0;
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 1.0;
        int velocity = 100;
        bool selected = false;
    };

    PianoRollEditor();
    ~PianoRollEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void addNote(int pitch, double startBeat,
                 double lengthBeats, int velocity = 100);

    void removeSelectedNotes();
    void clearNotes();

    void setTempo(double bpm);
    void setQuantization(double beats);
    void setPixelsPerBeat(double pixels);
    void setVisibleOctaves(int octaves);

    void setPlayheadBeat(double beat);

    const std::vector<Note>& getNotes() const;

    juce::MidiMessageSequence createMidiSequence() const;

    std::function<void()> onNotesChanged;
    std::function<void(const Note&)> onNoteSelected;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseWheelMove(
        const juce::MouseEvent& event,
        const juce::MouseWheelDetails& wheel
    ) override;

private:
    std::vector<Note> notes;

    int nextNoteId = 1;

    int lowestPitch = 36;
    int highestPitch = 96;

    int visibleOctaves = 5;

    double pixelsPerBeat = 80.0;
    double quantization = 0.25;
    double tempo = 120.0;
    double playheadBeat = 0.0;

    int keyboardWidth = 60;
    int noteHeight = 14;
    int rulerHeight = 28;

    int draggedNoteId = -1;

    bool dragging = false;
    bool resizing = false;

    double dragStartBeat = 0.0;
    double originalStartBeat = 0.0;
    double originalLength = 0.0;

    int originalPitch = 60;

    int getPitchAtY(int y) const;
    double getBeatAtX(int x) const;

    int getNoteX(const Note& note) const;
    int getNoteY(const Note& note) const;

    juce::Rectangle<int> getNoteBounds(const Note& note) const;

    double quantizeBeat(double beat) const;

    Note* findNote(int id);

    void drawKeyboard(juce::Graphics& g);
    void drawGrid(juce::Graphics& g);
    void drawNotes(juce::Graphics& g);
    void drawVelocityLane(juce::Graphics& g);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        PianoRollEditor
    )
};
