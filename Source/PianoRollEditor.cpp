#include "PianoRollEditor.h"

#include <algorithm>
#include <cmath>

PianoRollEditor::PianoRollEditor()
{
    setOpaque(true);
    setWantsKeyboardFocus(true);
}

PianoRollEditor::~PianoRollEditor() = default;

void PianoRollEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(22, 25, 31));

    drawKeyboard(g);
    drawGrid(g);
    drawNotes(g);
    drawVelocityLane(g);

    const int velocityHeight = 65;
    const int gridBottom = getHeight() - velocityHeight;

    const int playheadX =
        keyboardWidth +
        static_cast<int>(playheadBeat * pixelsPerBeat);

    g.setColour(juce::Colours::red);
    g.drawVerticalLine(
        playheadX,
        static_cast<float>(rulerHeight),
        static_cast<float>(gridBottom)
    );
}

void PianoRollEditor::resized()
{
}

void PianoRollEditor::addNote(
    int pitch,
    double startBeat,
    double lengthBeats,
    int velocity)
{
    Note note;

    note.id = nextNoteId++;
    note.pitch = juce::jlimit(0, 127, pitch);
    note.startBeat = quantizeBeat(juce::jmax(0.0, startBeat));
    note.lengthBeats = juce::jmax(0.0625, lengthBeats);
    note.velocity = juce::jlimit(1, 127, velocity);

    notes.push_back(note);

    repaint();

    if (onNotesChanged)
        onNotesChanged();
}

void PianoRollEditor::removeSelectedNotes()
{
    notes.erase(
        std::remove_if(
            notes.begin(),
            notes.end(),
            [](const Note& note)
            {
                return note.selected;
            }
        ),
        notes.end()
    );

    repaint();

    if (onNotesChanged)
        onNotesChanged();
}

void PianoRollEditor::clearNotes()
{
    notes.clear();

    repaint();

    if (onNotesChanged)
        onNotesChanged();
}

void PianoRollEditor::setTempo(double bpm)
{
    tempo = juce::jlimit(1.0, 999.0, bpm);
    repaint();
}

void PianoRollEditor::setQuantization(double beats)
{
    quantization = juce::jlimit(0.0625, 4.0, beats);
}

void PianoRollEditor::setPixelsPerBeat(double pixels)
{
    pixelsPerBeat = juce::jlimit(10.0, 400.0, pixels);
    repaint();
}

void PianoRollEditor::setVisibleOctaves(int octaves)
{
    visibleOctaves = juce::jlimit(1, 8, octaves);

    const int totalRows = visibleOctaves * 12;

    highestPitch = 96;
    lowestPitch = juce::jmax(0, highestPitch - totalRows);

    noteHeight = juce::jmax(
        8,
        (getHeight() - rulerHeight - 65) / totalRows
    );

    repaint();
}

void PianoRollEditor::setPlayheadBeat(double beat)
{
    playheadBeat = juce::jmax(0.0, beat);
    repaint();
}

const std::vector<PianoRollEditor::Note>&
PianoRollEditor::getNotes() const
{
    return notes;
}

juce::MidiMessageSequence
PianoRollEditor::createMidiSequence() const
{
    juce::MidiMessageSequence sequence;

    for (const auto& note : notes)
    {
        const double start = note.startBeat;
        const double end = start + note.lengthBeats;

        auto noteOn = juce::MidiMessage::noteOn(
            1,
            note.pitch,
            static_cast<juce::uint8>(note.velocity)
        );

        auto noteOff = juce::MidiMessage::noteOff(
            1,
            note.pitch
        );

        noteOn.setTimeStamp(start);
        noteOff.setTimeStamp(end);

        sequence.addEvent(noteOn);
        sequence.addEvent(noteOff);
    }

    sequence.updateMatchedPairs();
    sequence.sort();

    return sequence;
}

int PianoRollEditor::getPitchAtY(int y) const
{
    const int availableHeight =
        getHeight() - rulerHeight - 65;

    const int rows =
        juce::jmax(1, visibleOctaves * 12);

    const int rowHeight =
        juce::jmax(1, availableHeight / rows);

    const int row =
        (y - rulerHeight) / rowHeight;

    return juce::jlimit(
        lowestPitch,
        highestPitch,
        highestPitch - row
    );
}

double PianoRollEditor::getBeatAtX(int x) const
{
    return juce::jmax(
        0.0,
        static_cast<double>(x - keyboardWidth) /
        pixelsPerBeat
    );
}

int PianoRollEditor::getNoteX(const Note& note) const
{
    return keyboardWidth +
        static_cast<int>(
            note.startBeat * pixelsPerBeat
        );
}

int PianoRollEditor::getNoteY(const Note& note) const
{
    const int availableHeight =
        getHeight() - rulerHeight - 65;

    const int rows =
        juce::jmax(1, visibleOctaves * 12);

    const int rowHeight =
        juce::jmax(1, availableHeight / rows);

    return rulerHeight +
        (highestPitch - note.pitch) * rowHeight;
}

juce::Rectangle<int>
PianoRollEditor::getNoteBounds(const Note& note) const
{
    const int availableHeight =
        getHeight() - rulerHeight - 65;

    const int rows =
        juce::jmax(1, visibleOctaves * 12);

    const int rowHeight =
        juce::jmax(1, availableHeight / rows);

    const int x = getNoteX(note);
    const int y = getNoteY(note);

    const int width = juce::jmax(
        5,
        static_cast<int>(
            note.lengthBeats * pixelsPerBeat
        )
    );

    return {
        x,
        y,
        width,
        juce::jmax(4, rowHeight - 1)
    };
}

double PianoRollEditor::quantizeBeat(double beat) const
{
    if (quantization <= 0.0)
        return beat;

    return std::round(beat / quantization) *
        quantization;
}

PianoRollEditor::Note*
PianoRollEditor::findNote(int id)
{
    for (auto& note : notes)
    {
        if (note.id == id)
            return &note;
    }

    return nullptr;
}

void PianoRollEditor::drawKeyboard(juce::Graphics& g)
{
    const int availableHeight =
        getHeight() - rulerHeight - 65;

    const int rows =
        juce::jmax(1, visibleOctaves * 12);

    const int rowHeight =
        juce::jmax(1, availableHeight / rows);

    g.setColour(juce::Colour(35, 39, 47));

    g.fillRect(
        0,
        0,
        keyboardWidth,
        getHeight() - 65
    );

    for (int pitch = lowestPitch;
         pitch <= highestPitch;
         ++pitch)
    {
        const int y = getNoteY(
            Note { 0, pitch, 0.0, 1.0, 100, false }
        );

        if (y >= getHeight() - 65)
            continue;

        const int noteClass = pitch % 12;

        const bool blackKey =
            noteClass == 1 ||
            noteClass == 3 ||
            noteClass == 6 ||
            noteClass == 8 ||
            noteClass == 10;

        g.setColour(
            blackKey
                ? juce::Colour(43, 46, 53)
                : juce::Colour(220, 222, 226)
        );

        g.fillRect(
            0,
            y,
            keyboardWidth - 1,
            rowHeight - 1
        );

        if (noteClass == 0)
        {
            g.setColour(juce::Colours::black);

            g.setFont(10.0f);

            g.drawText(
                "C" + juce::String(pitch / 12 - 1),
                5,
                y,
                keyboardWidth - 10,
                rowHeight,
                juce::Justification::centredLeft
            );
        }
    }

    g.setColour(juce::Colour(75, 80, 90));

    g.drawVerticalLine(
        keyboardWidth,
        0.0f,
        static_cast<float>(getHeight())
    );
}

void PianoRollEditor::drawGrid(juce::Graphics& g)
{
    const int velocityHeight = 65;

    const int gridBottom =
        getHeight() - velocityHeight;

    const int gridHeight =
        gridBottom - rulerHeight;

    if (gridHeight <= 0)
        return;

    const int rows =
        juce::jmax(1, visibleOctaves * 12);

    const int rowHeight =
        juce::jmax(1, gridHeight / rows);

    const int firstX = keyboardWidth;

    const int lastX = getWidth();

    const double beatWidth = pixelsPerBeat;

    const int firstBeat = 0;

    const int lastBeat =
        static_cast<int>(
            (lastX - firstX) / beatWidth
        ) + 1;

    g.setColour(juce::Colour(53, 57, 67));

    for (int row = 0; row <= rows; ++row)
    {
        const int y =
            rulerHeight + row * rowHeight;

        g.drawHorizontalLine(
            y,
            static_cast<float>(firstX),
            static_cast<float>(lastX)
        );
    }

    for (int beat = firstBeat;
         beat <= lastBeat;
         ++beat)
    {
        const int x =
            firstX +
            static_cast<int>(beat * beatWidth);

        if (beat % 4 == 0)
            g.setColour(juce::Colour(95, 102, 118));
        else
            g.setColour(juce::Colour(49, 54, 64));

        g.drawVerticalLine(
            x,
            static_cast<float>(rulerHeight),
            static_cast<float>(gridBottom)
        );

        if (beat % 4 == 0)
        {
            g.setColour(juce::Colours::white);
            g.setFont(11.0f);

            g.drawText(
                juce::String(beat / 4 + 1),
                x + 3,
                3,
                35,
                rulerHeight - 5,
                juce::Justification::centredLeft
            );
        }
    }

    g.setColour(juce::Colour(35, 39, 47));

    g.fillRect(
        0,
        0,
        getWidth(),
        rulerHeight
    );

    g.setColour(juce::Colour(95, 102, 118));

    g.drawHorizontalLine(
        rulerHeight,
        0.0f,
        static_cast<float>(getWidth())
    );
}

void PianoRollEditor::drawNotes(juce::Graphics& g)
{
    for (const auto& note : notes)
    {
        const auto bounds = getNoteBounds(note);

        if (note.selected)
            g.setColour(juce::Colour(255, 190, 65));
        else
            g.setColour(juce::Colour(55, 180, 135));

        g.fillRoundedRectangle(
            bounds.toFloat(),
            3.0f
        );

        g.setColour(juce::Colours::white);

        g.drawRoundedRectangle(
            bounds.toFloat(),
            3.0f,
            1.0f
        );

        g.setColour(juce::Colours::black.withAlpha(0.3f));

        g.fillRect(
            bounds.getRight() - 5,
            bounds.getY(),
            5,
            bounds.getHeight()
        );
    }
}

void PianoRollEditor::drawVelocityLane(juce::Graphics& g)
{
    const int laneTop = getHeight() - 65;

    g.setColour(juce::Colour(29, 32, 39));

    g.fillRect(
        0,
        laneTop,
        getWidth(),
        65
    );

    g.setColour(juce::Colour(100, 105, 115));

    g.drawHorizontalLine(
        laneTop,
        0.0f,
        static_cast<float>(getWidth())
    );

    for (const auto& note : notes)
    {
        const int x =
            getNoteX(note) + 5;

        const int barHeight =
            note.velocity / 127 * 0 + note.velocity * 45 / 127;

        g.setColour(
            note.selected
                ? juce::Colour(255, 190, 65)
                : juce::Colour(55, 180, 135)
        );

        g.drawLine(
            static_cast<float>(x),
            static_cast<float>(laneTop + 55),
            static_cast<float>(x),
            static_cast<float>(laneTop + 55 - barHeight),
            3.0f
        );
    }
}

void PianoRollEditor::mouseDown(
    const juce::MouseEvent& event)
{
    if (event.mods.isRightButtonDown())
    {
        for (auto& note : notes)
        {
            if (getNoteBounds(note).contains(event.getPosition()))
            {
                note.selected = true;
                removeSelectedNotes();
                return;
            }
        }

        return;
    }

    if (event.y < rulerHeight ||
        event.y >= getHeight() - 65 ||
        event.x < keyboardWidth)
        return;

    for (auto& note : notes)
    {
        if (!getNoteBounds(note).contains(event.getPosition()))
            continue;

        for (auto& other : notes)
            other.selected = false;

        note.selected = true;

        draggedNoteId = note.id;

        dragging = true;

        const auto bounds = getNoteBounds(note);

        resizing =
            event.x >= bounds.getRight() - 8;

        dragStartBeat = getBeatAtX(event.x);
        originalStartBeat = note.startBeat;
        originalLength = note.lengthBeats;
        originalPitch = note.pitch;

        if (onNoteSelected)
            onNoteSelected(note);

        repaint();
        return;
    }

    for (auto& note : notes)
        note.selected = false;

    const int pitch = getPitchAtY(event.y);

    const double beat =
        quantizeBeat(getBeatAtX(event.x));

    addNote(pitch, beat, 1.0, 100);

    if (!notes.empty())
    {
        notes.back().selected = true;
        draggedNoteId = notes.back().id;
        dragging = true;
        resizing = false;

        dragStartBeat = getBeatAtX(event.x);
        originalStartBeat = notes.back().startBeat;
        originalLength = notes.back().lengthBeats;
        originalPitch = notes.back().pitch;
    }

    repaint();
}

void PianoRollEditor::mouseDrag(
    const juce::MouseEvent& event)
{
    if (!dragging)
        return;

    auto* note = findNote(draggedNoteId);

    if (note == nullptr)
        return;

    const double currentBeat =
        getBeatAtX(event.x);

    const double deltaBeat =
        currentBeat - dragStartBeat;

    if (resizing)
    {
        note->lengthBeats =
            juce::jmax(
                quantization,
                quantizeBeat(
                    originalLength + deltaBeat
                )
            );
    }
    else
    {
        note->startBeat =
            juce::jmax(
                0.0,
                quantizeBeat(
                    originalStartBeat + deltaBeat
                )
            );

        note->pitch = getPitchAtY(event.y);
    }

    repaint();
}

void PianoRollEditor::mouseUp(
    const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);

    if (dragging)
    {
        dragging = false;
        resizing = false;
        draggedNoteId = -1;

        if (onNotesChanged)
            onNotesChanged();
    }
}

void PianoRollEditor::mouseDoubleClick(
    const juce::MouseEvent& event)
{
    for (auto& note : notes)
    {
        if (getNoteBounds(note).contains(event.getPosition()))
        {
            note.selected = true;
            removeSelectedNotes();
            return;
        }
    }
}

void PianoRollEditor::mouseWheelMove(
    const juce::MouseEvent& event,
    const juce::MouseWheelDetails& wheel)
{
    juce::ignoreUnused(event);

    if (wheel.deltaY != 0.0f)
    {
        setPixelsPerBeat(
            pixelsPerBeat *
            (wheel.deltaY > 0.0f ? 1.1 : 0.9)
        );
    }
}
