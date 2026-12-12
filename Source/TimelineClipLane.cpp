#include "TimelineClipLane.h"

#include <algorithm>
#include <cmath>

TimelineClipLane::TimelineClipLane() = default;

TimelineClipLane::~TimelineClipLane()
{
    clearClips();
}

// Add clip.

void TimelineClipLane::addClip(TimelineClip* clip)
{
    if (clip == nullptr)
        return;

    for (auto* existing : clips)
    {
        if (existing == clip)
            return;
    }

    clips.push_back(clip);

    addAndMakeVisible(clip);

    connectClipCallbacks(clip);

    refreshClipLayout();
}

// Remove clip.

void TimelineClipLane::removeClip(TimelineClip* clip)
{
    if (clip == nullptr)
        return;

    auto iterator = std::find(
        clips.begin(),
        clips.end(),
        clip
    );

    if (iterator == clips.end())
        return;

    removeChildComponent(clip);

    clips.erase(iterator);

    if (selectedClip == clip)
        selectedClip = nullptr;

    refreshClipLayout();
}

// Clear clips.

void TimelineClipLane::clearClips()
{
    for (auto* clip : clips)
    {
        if (clip != nullptr)
            removeChildComponent(clip);
    }

    clips.clear();
    selectedClip = nullptr;

    repaint();
}

// Timeline scale.

void TimelineClipLane::setPixelsPerSecond(double pixels)
{
    pixelsPerSecond = juce::jlimit(
        1.0,
        2000.0,
        pixels
    );

    for (auto* clip : clips)
    {
        if (clip != nullptr)
            clip->setPixelsPerSecond(pixelsPerSecond);
    }

    refreshClipLayout();
}

double TimelineClipLane::getPixelsPerSecond() const
{
    return pixelsPerSecond;
}

// Timeline start.

void TimelineClipLane::setTimelineStart(double seconds)
{
    timelineStart = juce::jmax(0.0, seconds);
    refreshClipLayout();
}

double TimelineClipLane::getTimelineStart() const
{
    return timelineStart;
}

// Lane height.

void TimelineClipLane::setLaneHeight(int height)
{
    laneHeight = juce::jlimit(
        40,
        600,
        height
    );

    setSize(getWidth(), laneHeight);

    refreshClipLayout();
}

int TimelineClipLane::getLaneHeight() const
{
    return laneHeight;
}

// Layout.

void TimelineClipLane::refreshClipLayout()
{
    for (auto* clip : clips)
    {
        if (clip == nullptr)
            continue;

        const double relativeStart =
            clip->getStartTime() - timelineStart;

        const int x = juce::roundToInt(
            relativeStart * pixelsPerSecond
        );

        const int width = juce::jmax(
            10,
            juce::roundToInt(
                clip->getDuration() * pixelsPerSecond
            )
        );

        clip->setBounds(
            x,
            4,
            width,
            laneHeight - 8
        );
    }

    repaint();
}

void TimelineClipLane::updateClipPosition(
    TimelineClip* clip
)
{
    if (clip == nullptr)
        return;

    if (std::find(clips.begin(), clips.end(), clip)
        == clips.end())
        return;

    const double relativeStart =
        clip->getStartTime() - timelineStart;

    const int x = juce::roundToInt(
        relativeStart * pixelsPerSecond
    );

    const int width = juce::jmax(
        10,
        juce::roundToInt(
            clip->getDuration() * pixelsPerSecond
        )
    );

    clip->setBounds(
        x,
        4,
        width,
        laneHeight - 8
    );

    repaint();
}

// Selection.

void TimelineClipLane::selectClip(TimelineClip* clip)
{
    if (clip != nullptr &&
        std::find(clips.begin(), clips.end(), clip)
            == clips.end())
        return;

    selectedClip = clip;

    for (auto* current : clips)
    {
        if (current != nullptr)
            current->setSelected(current == selectedClip);
    }

    if (onClipSelected)
        onClipSelected(selectedClip);

    repaint();
}

TimelineClip* TimelineClipLane::getSelectedClip() const
{
    return selectedClip;
}

// Lane name.

void TimelineClipLane::setLaneName(
    const juce::String& name
)
{
    laneName = name;
    repaint();
}

juce::String TimelineClipLane::getLaneName() const
{
    return laneName;
}

// Lane color.

void TimelineClipLane::setLaneColour(
    juce::Colour colour
)
{
    laneColour = colour;
    repaint();
}

juce::Colour TimelineClipLane::getLaneColour() const
{
    return laneColour;
}

// Connect clip callbacks.

void TimelineClipLane::connectClipCallbacks(
    TimelineClip* clip
)
{
    if (clip == nullptr)
        return;

    clip->setPixelsPerSecond(pixelsPerSecond);

    clip->onSelected = [this](TimelineClip* selected)
    {
        selectClip(selected);
    };

    clip->onMoved = [this](
        TimelineClip* movedClip,
        double newStartTime)
    {
        if (movedClip == nullptr)
            return;

        movedClip->setStartTime(newStartTime);

        updateClipPosition(movedClip);

        if (onClipMoved)
            onClipMoved(movedClip, newStartTime);
    };

    clip->onResized = [this](
        TimelineClip* resizedClip,
        double newStartTime,
        double newDuration)
    {
        if (resizedClip == nullptr)
            return;

        resizedClip->setStartTime(newStartTime);
        resizedClip->setDuration(newDuration);

        updateClipPosition(resizedClip);

        if (onClipResized)
        {
            onClipResized(
                resizedClip,
                newStartTime,
                newDuration
            );
        }
    };
}

// Drawing.

void TimelineClipLane::paint(juce::Graphics& g)
{
    g.fillAll(laneColour);

    g.setColour(
        juce::Colours::white.withAlpha(0.12f)
    );

    g.drawHorizontalLine(
        0,
        0.0f,
        static_cast<float>(getWidth())
    );

    g.drawHorizontalLine(
        getHeight() - 1,
        0.0f,
        static_cast<float>(getWidth())
    );

    g.setColour(
        juce::Colours::white.withAlpha(0.5f)
    );

    g.setFont(10.0f);

    g.drawText(
        laneName,
        6,
        2,
        150,
        14,
        juce::Justification::centredLeft
    );
}

// Resize.

void TimelineClipLane::resized()
{
    refreshClipLayout();
}
