#include "ArrangementView.h"
#include <cmath>
#include <algorithm>

ArrangementView::ArrangementView()
{
    viewport.setViewedComponent(&trackContainer, false);
    viewport.setScrollBarsShown(true, false);
    viewport.setScrollOnDragEnabled(true);

    addAndMakeVisible(viewport);

    horizontalScrollBar.addListener(this);
    addAndMakeVisible(horizontalScrollBar);

    updateTimelineSize();
}

ArrangementView::~ArrangementView()
{
    horizontalScrollBar.removeListener(this);
    viewport.setViewedComponent(nullptr, false);
}

// Add an existing track.
// The WaveformTrackManager remains responsible for its lifetime.

void ArrangementView::addTrack(WaveformTrack* track)
{
    if (track == nullptr)
        return;

    if (std::find(
            trackPointers.begin(),
            trackPointers.end(),
            track) != trackPointers.end())
    {
        return;
    }

    trackPointers.push_back(track);

    trackContainer.addAndMakeVisible(track);

    track->setTrackHeight(trackHeight);

    refreshTrackLayout();
}

// Remove a track from the arrangement without deleting it.

void ArrangementView::removeTrack(WaveformTrack* track)
{
    if (track == nullptr)
        return;

    auto it = std::find(
        trackPointers.begin(),
        trackPointers.end(),
        track
    );

    if (it == trackPointers.end())
        return;

    trackContainer.removeChildComponent(track);
    trackPointers.erase(it);

    if (selectedTrack == track)
        selectedTrack = nullptr;

    refreshTrackLayout();
}

void ArrangementView::clearTracks()
{
    for (auto* track : trackPointers)
    {
        if (track != nullptr)
            trackContainer.removeChildComponent(track);
    }

    trackPointers.clear();
    selectedTrack = nullptr;

    refreshTrackLayout();
}

// Tempo.

void ArrangementView::setTempo(double bpm)
{
    tempo = juce::jlimit(20.0, 400.0, bpm);

    repaint();
}

double ArrangementView::getTempo() const
{
    return tempo;
}

// Time signature.

void ArrangementView::setTimeSignature(
    int numerator,
    int denominator
)
{
    if (numerator < 1 || numerator > 32)
        return;

    if (denominator != 1 &&
        denominator != 2 &&
        denominator != 4 &&
        denominator != 8 &&
        denominator != 16 &&
        denominator != 32)
    {
        return;
    }

    timeSignatureNumerator = numerator;
    timeSignatureDenominator = denominator;

    repaint();
}

// Horizontal scale.

void ArrangementView::setPixelsPerSecond(double pixels)
{
    pixelsPerSecond = juce::jlimit(
        10.0,
        2000.0,
        pixels
    );

    updateTimelineSize();
}

double ArrangementView::getPixelsPerSecond() const
{
    return pixelsPerSecond;
}

// Timeline length.

void ArrangementView::setTimelineLength(double seconds)
{
    timelineLength = juce::jlimit(
        1.0,
        86400.0,
        seconds
    );

    updateTimelineSize();
}

double ArrangementView::getTimelineLength() const
{
    return timelineLength;
}

// Playhead.

void ArrangementView::setPlayheadPosition(double seconds)
{
    playheadPosition = juce::jlimit(
        0.0,
        timelineLength,
        seconds
    );

    repaint();
}

double ArrangementView::getPlayheadPosition() const
{
    return playheadPosition;
}

// Zoom.

void ArrangementView::setHorizontalZoom(double zoom)
{
    horizontalZoom = juce::jlimit(
        0.1,
        20.0,
        zoom
    );

    pixelsPerSecond = 100.0 * horizontalZoom;

    updateTimelineSize();
}

void ArrangementView::zoomIn()
{
    setHorizontalZoom(horizontalZoom * 1.25);
}

void ArrangementView::zoomOut()
{
    setHorizontalZoom(horizontalZoom / 1.25);
}

void ArrangementView::scrollToStart()
{
    viewport.setViewPosition(0, 0);
    horizontalScrollBar.setCurrentRangeStart(0.0);
}

// Track height.

void ArrangementView::setTrackHeight(int height)
{
    trackHeight = juce::jlimit(55, 400, height);

    refreshTrackLayout();
}

// Refresh track positions.

void ArrangementView::refreshTrackLayout()
{
    const int contentWidth = juce::jmax(
        viewport.getWidth(),
        trackHeaderWidth +
        static_cast<int>(timelineLength * pixelsPerSecond)
    );

    const int contentHeight = juce::jmax(
        viewport.getHeight(),
        static_cast<int>(trackPointers.size()) * trackHeight
    );

    trackContainer.setSize(
        contentWidth,
        contentHeight
    );

    for (size_t i = 0; i < trackPointers.size(); ++i)
    {
        auto* track = trackPointers[i];

        if (track == nullptr)
            continue;

        track->setBounds(
            0,
            static_cast<int>(i) * trackHeight,
            contentWidth,
            trackHeight
        );
    }

    updateScrollBar();

    trackContainer.repaint();
    repaint();
}

// Component painting.

void ArrangementView::paint(juce::Graphics& g)
{
    g.fillAll(
        juce::Colour::fromRGB(25, 28, 34)
    );

    drawTimelineHeader(g);
    drawPlayhead(g);
}

// Layout.

void ArrangementView::resized()
{
    auto bounds = getLocalBounds();

    horizontalScrollBar.setBounds(
        bounds.removeFromBottom(16)
    );

    viewport.setBounds(bounds);

    updateTimelineSize();
}

// Timeline ruler.

void ArrangementView::drawTimelineHeader(juce::Graphics& g)
{
    auto header = getLocalBounds();

    header.removeFromBottom(16);

    g.setColour(
        juce::Colour::fromRGB(38, 42, 50)
    );

    g.fillRect(
        header.removeFromTop(timelineHeaderHeight)
    );

    g.setColour(juce::Colours::white);
    g.setFont(12.0f);

    g.drawText(
        "ARRANGEMENT",
        10,
        0,
        trackHeaderWidth - 20,
        timelineHeaderHeight,
        juce::Justification::centredLeft
    );

    const double scrollSeconds =
        static_cast<double>(viewport.getViewPositionX()) /
        pixelsPerSecond;

    const double beatDuration =
        60.0 / tempo *
        (4.0 / static_cast<double>(timeSignatureDenominator));

    const double barDuration =
        beatDuration * timeSignatureNumerator;

    if (barDuration <= 0.0)
        return;

    const double visibleSeconds =
        static_cast<double>(getWidth()) / pixelsPerSecond;

    const int firstBar = juce::jmax(
        0,
        static_cast<int>(scrollSeconds / barDuration)
    );

    const int lastBar = static_cast<int>(
        (scrollSeconds + visibleSeconds) / barDuration
    ) + 2;

    for (int bar = firstBar; bar <= lastBar; ++bar)
    {
        const double seconds = bar * barDuration;

        const int x =
            trackHeaderWidth +
            static_cast<int>(
                (seconds - scrollSeconds) * pixelsPerSecond
            );

        if (x < trackHeaderWidth || x >= getWidth())
            continue;

        g.setColour(
            juce::Colour::fromRGB(105, 112, 125)
        );

        g.drawVerticalLine(
            x,
            0.0f,
            static_cast<float>(timelineHeaderHeight)
        );

        g.setColour(juce::Colours::white);

        g.drawText(
            juce::String(bar + 1),
            x + 5,
            0,
            45,
            timelineHeaderHeight,
            juce::Justification::centredLeft
        );
    }
}

// Beat grid.

void ArrangementView::drawBeatGrid(juce::Graphics& g)
{
    const double beatDuration =
        60.0 / tempo *
        (4.0 / static_cast<double>(timeSignatureDenominator));

    if (beatDuration <= 0.0)
        return;

    const double scrollSeconds =
        static_cast<double>(viewport.getViewPositionX()) /
        pixelsPerSecond;

    const double visibleSeconds =
        static_cast<double>(getWidth()) / pixelsPerSecond;

    const int firstBeat = juce::jmax(
        0,
        static_cast<int>(scrollSeconds / beatDuration)
    );

    const int lastBeat = static_cast<int>(
        (scrollSeconds + visibleSeconds) / beatDuration
    ) + 2;

    for (int beat = firstBeat; beat <= lastBeat; ++beat)
    {
        const double seconds = beat * beatDuration;

        const int x =
            trackHeaderWidth +
            static_cast<int>(
                (seconds - scrollSeconds) * pixelsPerSecond
            );

        if (x < trackHeaderWidth || x >= getWidth())
            continue;

        const bool isBar =
            beat % timeSignatureNumerator == 0;

        g.setColour(
            isBar
                ? juce::Colour::fromRGB(75, 82, 95)
                : juce::Colour::fromRGB(45, 50, 60)
        );

        g.drawVerticalLine(
            x,
            static_cast<float>(timelineHeaderHeight),
            static_cast<float>(getHeight() - 16)
        );
    }
}

// Playhead.

void ArrangementView::drawPlayhead(juce::Graphics& g)
{
    const double scrollSeconds =
        static_cast<double>(viewport.getViewPositionX()) /
        pixelsPerSecond;

    const int x =
        trackHeaderWidth +
        static_cast<int>(
            (playheadPosition - scrollSeconds) *
            pixelsPerSecond
        );

    if (x < trackHeaderWidth || x >= getWidth())
        return;

    g.setColour(juce::Colours::red);

    g.drawLine(
        static_cast<float>(x),
        static_cast<float>(timelineHeaderHeight),
        static_cast<float>(x),
        static_cast<float>(getHeight() - 16),
        2.0f
    );

    // JUCE 9 Graphics has no fillTriangle - draw the playhead
    // marker as a filled path instead (same shape).
    juce::Path playheadTriangle;

    playheadTriangle.addTriangle(
        static_cast<float>(x - 6),
        static_cast<float>(timelineHeaderHeight),
        static_cast<float>(x + 6),
        static_cast<float>(timelineHeaderHeight),
        static_cast<float>(x),
        static_cast<float>(timelineHeaderHeight + 10)
    );

    g.fillPath(playheadTriangle);
}

// Timeline sizing.

void ArrangementView::updateTimelineSize()
{
    const int contentWidth = juce::jmax(
        viewport.getWidth(),
        trackHeaderWidth +
        static_cast<int>(timelineLength * pixelsPerSecond)
    );

    const int contentHeight = juce::jmax(
        viewport.getHeight(),
        static_cast<int>(trackPointers.size()) * trackHeight
    );

    trackContainer.setSize(
        contentWidth,
        contentHeight
    );

    refreshTrackLayout();
    updateScrollBar();
    repaint();
}

// Scroll bar.

void ArrangementView::updateScrollBar()
{
    const double totalWidth =
        static_cast<double>(trackContainer.getWidth());

    const double visibleWidth =
        static_cast<double>(viewport.getWidth());

    horizontalScrollBar.setRangeLimits(
        0.0,
        juce::jmax(totalWidth, visibleWidth)
    );

    horizontalScrollBar.setCurrentRange(
        static_cast<double>(viewport.getViewPositionX()),
        visibleWidth
    );
}

void ArrangementView::scrollBarMoved(
    juce::ScrollBar* scrollBar,
    double newRangeStart
)
{
    if (scrollBar != &horizontalScrollBar)
        return;

    viewport.setViewPosition(
        static_cast<int>(newRangeStart),
        viewport.getViewPositionY()
    );

    repaint();
}

// Mouse interaction.

void ArrangementView::mouseDown(
    const juce::MouseEvent& event
)
{
    if (event.y < timelineHeaderHeight)
    {
        draggingPlayhead = true;
        updatePlayheadFromMouse(event.x);
        return;
    }

    const int contentY =
        event.y - timelineHeaderHeight +
        viewport.getViewPositionY();

    const int trackIndex =
        contentY / juce::jmax(1, trackHeight);

    if (trackIndex >= 0 &&
        trackIndex < static_cast<int>(trackPointers.size()))
    {
        selectedTrack =
            trackPointers[static_cast<size_t>(trackIndex)];

        if (onTrackSelected)
            onTrackSelected(selectedTrack);

        repaint();
    }
}

void ArrangementView::mouseDrag(
    const juce::MouseEvent& event
)
{
    if (draggingPlayhead)
        updatePlayheadFromMouse(event.x);
}

void ArrangementView::mouseWheelMove(
    const juce::MouseEvent& event,
    const juce::MouseWheelDetails& wheel
)
{
    if (event.mods.isCommandDown() ||
        event.mods.isCtrlDown())
    {
        if (wheel.deltaY > 0.0f)
            zoomIn();
        else if (wheel.deltaY < 0.0f)
            zoomOut();
    }
    else
    {
        const int currentX =
            viewport.getViewPositionX();

        const int newX = juce::jmax(
            0,
            currentX - static_cast<int>(wheel.deltaY * 500.0f)
        );

        viewport.setViewPosition(
            newX,
            viewport.getViewPositionY()
        );

        horizontalScrollBar.setCurrentRangeStart(
            static_cast<double>(newX)
        );

        repaint();
    }
}

// Convert mouse position to time.

void ArrangementView::updatePlayheadFromMouse(int mouseX)
{
    const double scrollSeconds =
        static_cast<double>(viewport.getViewPositionX()) /
        pixelsPerSecond;

    const double seconds =
        scrollSeconds +
        static_cast<double>(mouseX - trackHeaderWidth) /
        pixelsPerSecond;

    setPlayheadPosition(seconds);

    if (onPlayheadChanged)
        onPlayheadChanged(playheadPosition);
}

// Time conversions.

int ArrangementView::getTimelineX(double seconds) const
{
    return trackHeaderWidth +
        static_cast<int>(seconds * pixelsPerSecond);
}

double ArrangementView::getTimeFromX(int x) const
{
    return static_cast<double>(x - trackHeaderWidth) /
        pixelsPerSecond;
}
