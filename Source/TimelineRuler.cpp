#include "TimelineRuler.h"

#include <cmath>
#include <algorithm>

TimelineRuler::TimelineRuler() = default;

TimelineRuler::~TimelineRuler() = default;

// --------------------------------------------------
// TEMPO
// --------------------------------------------------

void TimelineRuler::setTempo(double bpm)
{
    tempo = juce::jlimit(1.0, 999.0, bpm);
    repaint();
}

double TimelineRuler::getTempo() const
{
    return tempo;
}

// --------------------------------------------------
// TIME SIGNATURE
// --------------------------------------------------

void TimelineRuler::setTimeSignature(
    int numerator,
    int denominator
)
{
    timeSignatureNumerator = juce::jlimit(
        1, 32, numerator
    );

    // Musical note denominators are powers of two.
    const int validDenominators[] = {
        1, 2, 4, 8, 16, 32
    };

    bool valid = false;

    for (int value : validDenominators)
    {
        if (value == denominator)
        {
            valid = true;
            break;
        }
    }

    if (valid)
        timeSignatureDenominator = denominator;

    repaint();
}

int TimelineRuler::getTimeSignatureNumerator() const
{
    return timeSignatureNumerator;
}

int TimelineRuler::getTimeSignatureDenominator() const
{
    return timeSignatureDenominator;
}

// --------------------------------------------------
// TIMELINE SCALE
// --------------------------------------------------

void TimelineRuler::setPixelsPerSecond(double pixels)
{
    pixelsPerSecond = juce::jlimit(
        1.0, 2000.0, pixels
    );

    repaint();
}

double TimelineRuler::getPixelsPerSecond() const
{
    return pixelsPerSecond;
}

void TimelineRuler::setTimelineStart(double seconds)
{
    timelineStart = juce::jmax(0.0, seconds);
    repaint();
}

double TimelineRuler::getTimelineStart() const
{
    return timelineStart;
}

// --------------------------------------------------
// DISPLAY SETTINGS
// --------------------------------------------------

void TimelineRuler::setRulerHeight(int height)
{
    rulerHeight = juce::jlimit(
        20, 120, height
    );

    setSize(getWidth(), rulerHeight);
    repaint();
}

int TimelineRuler::getRulerHeight() const
{
    return rulerHeight;
}

void TimelineRuler::setShowSeconds(bool shouldShow)
{
    showSeconds = shouldShow;
    repaint();
}

void TimelineRuler::setShowBarsAndBeats(bool shouldShow)
{
    showBarsAndBeats = shouldShow;
    repaint();
}

// --------------------------------------------------
// MUSICAL TIME CALCULATIONS
// --------------------------------------------------

double TimelineRuler::getSecondsPerBeat() const
{
    return (60.0 / tempo) *
        (4.0 / timeSignatureDenominator);
}

double TimelineRuler::getSecondsPerBar() const
{
    return getSecondsPerBeat() *
        timeSignatureNumerator;
}

// --------------------------------------------------
// POSITION CONVERSION
// --------------------------------------------------

double TimelineRuler::getTimeAtPosition(int x) const
{
    return timelineStart +
        (static_cast<double>(x) / pixelsPerSecond);
}

int TimelineRuler::getPositionAtTime(double seconds) const
{
    return juce::roundToInt(
        (seconds - timelineStart) * pixelsPerSecond
    );
}

// --------------------------------------------------
// DRAWING
// --------------------------------------------------

void TimelineRuler::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    g.fillAll(
        juce::Colour::fromRGB(31, 35, 44)
    );

    g.setColour(
        juce::Colour::fromRGB(65, 72, 85)
    );

    g.drawHorizontalLine(
        getHeight() - 1,
        0.0f,
        static_cast<float>(getWidth())
    );

    if (showBarsAndBeats)
        drawBeatGrid(g, bounds);

    if (showBarsAndBeats)
        drawBarNumbers(g, bounds);

    if (showSeconds)
        drawTimeMarkers(g, bounds);
}

// --------------------------------------------------
// BEAT GRID
// --------------------------------------------------

void TimelineRuler::drawBeatGrid(
    juce::Graphics& g,
    juce::Rectangle<int> bounds
)
{
    const double secondsPerBeat =
        getSecondsPerBeat();

    const double secondsPerBar =
        getSecondsPerBar();

    if (secondsPerBeat <= 0.0 ||
        secondsPerBar <= 0.0)
        return;

    const double visibleStart = timelineStart;

    const double visibleEnd =
        timelineStart +
        static_cast<double>(bounds.getWidth())
            / pixelsPerSecond;

    const int firstBeat = juce::jmax(
        0,
        static_cast<int>(
            std::floor(visibleStart / secondsPerBeat)
        )
    );

    const int lastBeat = static_cast<int>(
        std::ceil(visibleEnd / secondsPerBeat)
    );

    for (int beat = firstBeat; beat <= lastBeat; ++beat)
    {
        const double time =
            beat * secondsPerBeat;

        const int x = getPositionAtTime(time);

        const bool isBar =
            beat % timeSignatureNumerator == 0;

        g.setColour(
            isBar
                ? juce::Colour::fromRGB(125, 140, 165)
                : juce::Colour::fromRGB(70, 78, 92)
        );

        g.drawVerticalLine(
            x,
            0.0f,
            static_cast<float>(bounds.getHeight())
        );
    }
}

// --------------------------------------------------
// BAR NUMBERS
// --------------------------------------------------

void TimelineRuler::drawBarNumbers(
    juce::Graphics& g,
    juce::Rectangle<int> bounds
)
{
    const double secondsPerBar =
        getSecondsPerBar();

    if (secondsPerBar <= 0.0)
        return;

    const double visibleEnd =
        timelineStart +
        static_cast<double>(bounds.getWidth())
            / pixelsPerSecond;

    const int firstBar = juce::jmax(
        0,
        static_cast<int>(
            std::floor(timelineStart / secondsPerBar)
        )
    );

    const int lastBar = static_cast<int>(
        std::ceil(visibleEnd / secondsPerBar)
    );

    g.setFont(
        juce::Font(11.0f, juce::Font::bold)
    );

    for (int bar = firstBar; bar <= lastBar; ++bar)
    {
        const double time =
            bar * secondsPerBar;

        const int x = getPositionAtTime(time);

        g.setColour(
            juce::Colours::white
        );

        g.drawText(
            juce::String(bar + 1),
            x + 4,
            2,
            40,
            14,
            juce::Justification::centredLeft
        );
    }
}

// --------------------------------------------------
// TIME MARKERS
// --------------------------------------------------

void TimelineRuler::drawTimeMarkers(
    juce::Graphics& g,
    juce::Rectangle<int> bounds
)
{
    const double visibleEnd =
        timelineStart +
        static_cast<double>(bounds.getWidth())
            / pixelsPerSecond;

    const double interval =
        pixelsPerSecond >= 80.0 ? 1.0 :
        pixelsPerSecond >= 20.0 ? 5.0 :
        pixelsPerSecond >= 5.0 ? 10.0 : 30.0;

    const int firstMarker = static_cast<int>(
        std::ceil(timelineStart / interval)
    );

    const int lastMarker = static_cast<int>(
        std::floor(visibleEnd / interval)
    );

    g.setFont(9.0f);

    for (int marker = firstMarker;
         marker <= lastMarker;
         ++marker)
    {
        const double time =
            marker * interval;

        const int x = getPositionAtTime(time);

        const int totalSeconds =
            static_cast<int>(std::round(time));

        const int minutes = totalSeconds / 60;
        const int seconds = totalSeconds % 60;

        const juce::String label =
            juce::String(minutes).paddedLeft('0', 2)
            + ":"
            + juce::String(seconds).paddedLeft('0', 2);

        g.setColour(
            juce::Colours::lightgrey
        );

        g.drawText(
            label,
            x + 3,
            getHeight() - 13,
            55,
            11,
            juce::Justification::centredLeft
        );
    }
}

// --------------------------------------------------
// MOUSE INTERACTION
// --------------------------------------------------

void TimelineRuler::mouseDown(
    const juce::MouseEvent& event
)
{
    const double time =
        getTimeAtPosition(event.x);

    if (onPositionSelected)
        onPositionSelected(time);
}

void TimelineRuler::mouseDrag(
    const juce::MouseEvent& event
)
{
    const double time =
        getTimeAtPosition(event.x);

    if (onPositionSelected)
        onPositionSelected(time);
}
