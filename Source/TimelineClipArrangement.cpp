#include "TimelineClipArrangement.h"

#include <algorithm>
#include <cmath>

TimelineClipArrangement::TimelineClipArrangement()
{
    addAndMakeVisible(timelineRuler);
    addAndMakeVisible(viewport);

    viewport.setViewedComponent(&laneContainer, false);
    viewport.setScrollBarsShown(true, true);

    viewport.getHorizontalScrollBar().addListener(this);

    timelineRuler.setRulerHeight(rulerHeight);
    timelineRuler.setPixelsPerSecond(pixelsPerSecond);
    timelineRuler.setTempo(120.0);

    timelineRuler.onPositionSelected =
        [this](double seconds)
    {
        setPlayheadPosition(seconds);

        if (onPlayheadChanged)
            onPlayheadChanged(seconds);
    };

    laneContainer.setSize(minimumLaneWidth, 0);

    refreshLayout();
}

TimelineClipArrangement::~TimelineClipArrangement()
{
    viewport.getHorizontalScrollBar().removeListener(this);

    viewport.setViewedComponent(nullptr, false);

    lanes.clear();

    clipManager.removeAllClips();
}

// --------------------------------------------------
// LANE CREATION
// --------------------------------------------------

TimelineClipLane* TimelineClipArrangement::addAudioLane(
    const juce::String& name
)
{
    auto lane = std::make_unique<TimelineClipLane>();

    lane->setLaneName(name);
    lane->setLaneHeight(laneHeight);
    lane->setPixelsPerSecond(pixelsPerSecond);
    lane->setTimelineStart(0.0);

    lane->setLaneColour(
        juce::Colour::fromRGB(38, 48, 60)
    );

    auto* result = lane.get();

    result->onClipSelected =
        [this](TimelineClip* clip)
    {
        if (clip != nullptr)
            clipManager.selectClip(clip->getClipId());
    };

    result->onClipMoved =
        [this](TimelineClip* clip, double newStartTime)
    {
        if (clip == nullptr)
            return;

        clipManager.moveClip(
            clip->getClipId(),
            newStartTime
        );

        updateContainerSize();
    };

    result->onClipResized =
        [this](
            TimelineClip* clip,
            double newStartTime,
            double newDuration)
    {
        if (clip == nullptr)
            return;

        clipManager.moveClip(
            clip->getClipId(),
            newStartTime
        );

        clipManager.resizeClip(
            clip->getClipId(),
            newDuration
        );

        updateContainerSize();
    };

    laneContainer.addAndMakeVisible(result);

    lanes.push_back(std::move(lane));

    refreshLayout();

    return result;
}

TimelineClipLane* TimelineClipArrangement::addMidiLane(
    const juce::String& name
)
{
    auto* lane = addAudioLane(name);

    if (lane != nullptr)
    {
        lane->setLaneColour(
            juce::Colour::fromRGB(65, 48, 95)
        );
    }

    return lane;
}

// --------------------------------------------------
// REMOVE LANES
// --------------------------------------------------

bool TimelineClipArrangement::removeLane(int index)
{
    if (index < 0 ||
        index >= static_cast<int>(lanes.size()))
        return false;

    auto* lane = lanes[static_cast<size_t>(index)].get();

    std::vector<juce::String> clipIds;

    for (int i = 0; i < lane->getNumChildComponents(); ++i)
    {
        auto* clip = dynamic_cast<TimelineClip*>(
            lane->getChildComponent(i)
        );

        if (clip != nullptr)
            clipIds.push_back(clip->getClipId());
    }

    laneContainer.removeChildComponent(lane);

    lanes.erase(lanes.begin() + index);

    for (const auto& id : clipIds)
        clipManager.removeClip(id);

    refreshLayout();

    return true;
}

void TimelineClipArrangement::removeAllLanes()
{
    lanes.clear();

    clipManager.removeAllClips();

    refreshLayout();
}

// --------------------------------------------------
// CLIP CREATION
// --------------------------------------------------

TimelineClip* TimelineClipArrangement::addAudioClip(
    int laneIndex,
    const juce::String& name
)
{
    auto* lane = getLane(laneIndex);

    if (lane == nullptr)
        return nullptr;

    auto* clip = clipManager.addAudioClip(name);

    if (clip == nullptr)
        return nullptr;

    lane->addClip(clip);

    updateContainerSize();

    return clip;
}

TimelineClip* TimelineClipArrangement::addMidiClip(
    int laneIndex,
    const juce::String& name
)
{
    auto* lane = getLane(laneIndex);

    if (lane == nullptr)
        return nullptr;

    auto* clip = clipManager.addMidiClip(name);

    if (clip == nullptr)
        return nullptr;

    lane->addClip(clip);

    updateContainerSize();

    return clip;
}

TimelineClip* TimelineClipArrangement::importAudioFile(
    int laneIndex,
    const juce::File& audioFile
)
{
    auto* lane = getLane(laneIndex);

    if (lane == nullptr)
        return nullptr;

    auto* clip = clipManager.importAudioFile(audioFile);

    if (clip == nullptr)
        return nullptr;

    lane->addClip(clip);

    updateContainerSize();

    return clip;
}

// --------------------------------------------------
// CLIP REMOVAL
// --------------------------------------------------

bool TimelineClipArrangement::removeClip(
    const juce::String& clipId
)
{
    auto* clip = clipManager.getClip(clipId);

    if (clip == nullptr)
        return false;

    for (auto& lane : lanes)
        lane->removeClip(clip);

    const bool removed = clipManager.removeClip(clipId);

    updateContainerSize();

    return removed;
}

// --------------------------------------------------
// ACCESS
// --------------------------------------------------

TimelineClipLane* TimelineClipArrangement::getLane(int index)
{
    if (index < 0 ||
        index >= static_cast<int>(lanes.size()))
        return nullptr;

    return lanes[static_cast<size_t>(index)].get();
}

int TimelineClipArrangement::getNumLanes() const
{
    return static_cast<int>(lanes.size());
}

TimelineClipManager&
TimelineClipArrangement::getClipManager()
{
    return clipManager;
}

TimelineRuler&
TimelineClipArrangement::getTimelineRuler()
{
    return timelineRuler;
}

// --------------------------------------------------
// TEMPO AND TIME SIGNATURE
// --------------------------------------------------

void TimelineClipArrangement::setTempo(double bpm)
{
    timelineRuler.setTempo(bpm);
}

double TimelineClipArrangement::getTempo() const
{
    return timelineRuler.getTempo();
}

void TimelineClipArrangement::setTimeSignature(
    int numerator,
    int denominator
)
{
    timelineRuler.setTimeSignature(
        numerator,
        denominator
    );
}

// --------------------------------------------------
// TIMELINE SCALE
// --------------------------------------------------

void TimelineClipArrangement::setPixelsPerSecond(
    double pixels
)
{
    pixelsPerSecond = juce::jlimit(
        1.0,
        2000.0,
        pixels
    );

    timelineRuler.setPixelsPerSecond(
        pixelsPerSecond
    );

    for (auto& lane : lanes)
    {
        lane->setPixelsPerSecond(pixelsPerSecond);
        lane->setTimelineStart(0.0);
    }

    refreshLayout();

    // Preserve the visible time when zooming.
    const int scrollX = juce::roundToInt(
        timelineStart * pixelsPerSecond
    );

    viewport.setViewPosition(
        scrollX,
        viewport.getViewPositionY()
    );
}

double TimelineClipArrangement::getPixelsPerSecond() const
{
    return pixelsPerSecond;
}

void TimelineClipArrangement::setTimelineStart(double seconds)
{
    timelineStart = juce::jmax(0.0, seconds);

    const int scrollX = juce::roundToInt(
        timelineStart * pixelsPerSecond
    );

    viewport.setViewPosition(
        scrollX,
        viewport.getViewPositionY()
    );

    timelineRuler.setTimelineStart(timelineStart);
}

double TimelineClipArrangement::getTimelineStart() const
{
    return timelineStart;
}

// --------------------------------------------------
// LANE HEIGHT
// --------------------------------------------------

void TimelineClipArrangement::setLaneHeight(int height)
{
    laneHeight = juce::jlimit(40, 600, height);

    for (auto& lane : lanes)
        lane->setLaneHeight(laneHeight);

    refreshLayout();
}

int TimelineClipArrangement::getLaneHeight() const
{
    return laneHeight;
}

// --------------------------------------------------
// ZOOM
// --------------------------------------------------

void TimelineClipArrangement::zoomIn()
{
    setPixelsPerSecond(pixelsPerSecond * 1.25);
}

void TimelineClipArrangement::zoomOut()
{
    setPixelsPerSecond(pixelsPerSecond / 1.25);
}

void TimelineClipArrangement::resetZoom()
{
    setPixelsPerSecond(100.0);
}

// --------------------------------------------------
// PLAYHEAD
// --------------------------------------------------

void TimelineClipArrangement::setPlayheadPosition(
    double seconds
)
{
    playheadPosition = juce::jmax(0.0, seconds);

    updatePlayheadDisplay();
}

double TimelineClipArrangement::getPlayheadPosition() const
{
    return playheadPosition;
}

void TimelineClipArrangement::updatePlayheadDisplay()
{
    timelineRuler.repaint();
}

// --------------------------------------------------
// SELECTION
// --------------------------------------------------

TimelineClip* TimelineClipArrangement::getSelectedClip() const
{
    return clipManager.getSelectedClip();
}

void TimelineClipArrangement::clearSelection()
{
    clipManager.clearSelection();
}

// --------------------------------------------------
// PROJECT DURATION
// --------------------------------------------------

double TimelineClipArrangement::getProjectDuration() const
{
    return clipManager.getProjectDuration();
}

// --------------------------------------------------
// LAYOUT
// --------------------------------------------------

void TimelineClipArrangement::refreshLayout()
{
    int y = 0;

    for (auto& lane : lanes)
    {
        lane->setTimelineStart(0.0);
        lane->setPixelsPerSecond(pixelsPerSecond);

        lane->setBounds(
            0,
            y,
            minimumLaneWidth,
            laneHeight
        );

        lane->refreshClipLayout();

        y += laneHeight;
    }

    updateContainerSize();

    repaint();
}

void TimelineClipArrangement::updateContainerSize()
{
    const double projectWidth =
        getProjectDuration() * pixelsPerSecond;

    const int requiredWidth = juce::jmax(
        minimumLaneWidth,
        juce::roundToInt(projectWidth) + 300
    );

    const int requiredHeight =
        static_cast<int>(lanes.size()) * laneHeight;

    laneContainer.setSize(
        requiredWidth,
        requiredHeight
    );

    for (int i = 0; i < static_cast<int>(lanes.size()); ++i)
    {
        lanes[static_cast<size_t>(i)]->setBounds(
            0,
            i * laneHeight,
            requiredWidth,
            laneHeight
        );
    }
}

// --------------------------------------------------
// HORIZONTAL SCROLL SYNCHRONIZATION
// --------------------------------------------------

void TimelineClipArrangement::scrollBarMoved(
    juce::ScrollBar* scrollBar,
    double newRangeStart
)
{
    if (scrollBar != &viewport.getHorizontalScrollBar())
        return;

    timelineStart = newRangeStart / pixelsPerSecond;

    timelineRuler.setTimelineStart(timelineStart);
}

// --------------------------------------------------
// DRAWING AND RESIZING
// --------------------------------------------------

void TimelineClipArrangement::paint(juce::Graphics& g)
{
    g.fillAll(
        juce::Colour::fromRGB(22, 25, 32)
    );
}

void TimelineClipArrangement::resized()
{
    auto bounds = getLocalBounds();

    timelineRuler.setBounds(
        bounds.removeFromTop(rulerHeight)
    );

    viewport.setBounds(bounds);

    updateContainerSize();

    timelineRuler.setTimelineStart(
        static_cast<double>(viewport.getViewPositionX())
            / pixelsPerSecond
    );
}
