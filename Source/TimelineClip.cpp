#include "TimelineClip.h"

// Height of the name header strip at the top of the clip. The
// embedded waveform display sits below it (see resized()).
namespace
{
    constexpr int timelineClipHeaderHeight = 16;
}

TimelineClip::TimelineClip(
    const juce::String& name,
    ClipType type)
    : clipName(name),
      clipType(type)
{
    clipId = juce::Uuid().toString();

    addAndMakeVisible(waveformDisplay);

    // The waveform is display-only: mouse events must reach the
    // clip itself so dragging and edge resizing work.
    waveformDisplay.setInterceptsMouseClicks(false, false);

    updateWaveformAppearance();
}

TimelineClip::~TimelineClip() = default;

juce::String TimelineClip::getClipId() const
{
    return clipId;
}

juce::String TimelineClip::getClipName() const
{
    return clipName;
}

void TimelineClip::setClipName(const juce::String& name)
{
    clipName = name;
    repaint();
}

bool TimelineClip::loadAudioFile(const juce::File& file)
{
    if (!waveformDisplay.loadAudioFile(file))
        return false;

    sourceFile = file;
    repaint();

    return true;
}

juce::File TimelineClip::getSourceFile() const
{
    return sourceFile;
}

void TimelineClip::setStartTime(double seconds)
{
    startTime = juce::jmax(0.0, seconds);
}

double TimelineClip::getStartTime() const
{
    return startTime;
}

void TimelineClip::setDuration(double seconds)
{
    duration = juce::jmax(0.01, seconds);
}

double TimelineClip::getDuration() const
{
    return duration;
}

void TimelineClip::setSourceOffset(double seconds)
{
    sourceOffset = juce::jmax(0.0, seconds);
}

double TimelineClip::getSourceOffset() const
{
    return sourceOffset;
}

void TimelineClip::setClipGain(float gain)
{
    clipGain = juce::jmax(0.0f, gain);
}

float TimelineClip::getClipGain() const
{
    return clipGain;
}

void TimelineClip::setMuted(bool shouldMute)
{
    if (muted == shouldMute)
        return;

    muted = shouldMute;
    updateWaveformAppearance();
    repaint();
}

bool TimelineClip::isMuted() const
{
    return muted;
}

void TimelineClip::setSelected(bool shouldSelect)
{
    if (selected == shouldSelect)
        return;

    selected = shouldSelect;
    repaint();
}

bool TimelineClip::isSelected() const
{
    return selected;
}

void TimelineClip::setClipColour(juce::Colour colour)
{
    clipColour = colour;
    updateWaveformAppearance();
    repaint();
}

juce::Colour TimelineClip::getClipColour() const
{
    return clipColour;
}

void TimelineClip::setFadeIn(double seconds)
{
    fadeIn = juce::jlimit(0.0, duration, seconds);
    repaint();
}

void TimelineClip::setFadeOut(double seconds)
{
    fadeOut = juce::jlimit(0.0, duration, seconds);
    repaint();
}

double TimelineClip::getFadeIn() const
{
    return fadeIn;
}

double TimelineClip::getFadeOut() const
{
    return fadeOut;
}

TimelineClip::ClipType TimelineClip::getClipType() const
{
    return clipType;
}

WaveformDisplay& TimelineClip::getWaveformDisplay()
{
    return waveformDisplay;
}

void TimelineClip::setPixelsPerSecond(double pixels)
{
    pixelsPerSecond = juce::jlimit(1.0, 2000.0, pixels);
    repaint();
}

void TimelineClip::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    const auto bodyColour = muted
        ? clipColour.withMultipliedSaturation(0.25f)
                    .withMultipliedBrightness(0.7f)
        : clipColour;

    g.setColour(bodyColour);
    g.fillRoundedRectangle(bounds, 4.0f);

    // Header band carrying the clip name.
    const auto headerBounds = getLocalBounds()
        .withHeight(timelineClipHeaderHeight)
        .reduced(2, 2);

    g.setColour(bodyColour.withMultipliedBrightness(0.72f));
    g.fillRect(headerBounds);

    g.setColour(juce::Colours::white);
    g.setFont(11.0f);
    g.drawText(
        muted ? clipName + " (muted)" : clipName,
        headerBounds.withTrimmedLeft(2),
        juce::Justification::centredLeft,
        true
    );

    // Fade indicators: translucent wedges in the header band
    // whose widths are the fade lengths at the current zoom.
    const int maximumFadeWidth = getWidth() / 2;

    const int fadeInWidth = juce::jmin(
        maximumFadeWidth,
        static_cast<int>(fadeIn * pixelsPerSecond)
    );

    if (fadeInWidth > 0)
    {
        juce::Path fadeInPath;
        fadeInPath.addTriangle(
            2.0f, 2.0f,
            2.0f + static_cast<float>(fadeInWidth), 2.0f,
            2.0f, static_cast<float>(timelineClipHeaderHeight - 2)
        );

        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.fillPath(fadeInPath);
    }

    const int fadeOutWidth = juce::jmin(
        maximumFadeWidth,
        static_cast<int>(fadeOut * pixelsPerSecond)
    );

    if (fadeOutWidth > 0)
    {
        const float right = static_cast<float>(getWidth() - 2);

        juce::Path fadeOutPath;
        fadeOutPath.addTriangle(
            right, 2.0f,
            right - static_cast<float>(fadeOutWidth), 2.0f,
            right, static_cast<float>(timelineClipHeaderHeight - 2)
        );

        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.fillPath(fadeOutPath);
    }

    // Border, with a bright outline while selected.
    if (selected)
    {
        g.setColour(juce::Colours::white);
        g.drawRoundedRectangle(bounds.reduced(0.75f), 4.0f, 1.5f);
    }
    else
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);
    }
}

void TimelineClip::resized()
{
    auto bounds = getLocalBounds().reduced(2);
    bounds.removeFromTop(timelineClipHeaderHeight - 2);

    waveformDisplay.setBounds(bounds);
}

void TimelineClip::mouseDown(const juce::MouseEvent& event)
{
    selected = true;

    if (onSelected)
        onSelected(this);

    activeResizeEdge = getResizeEdge(event.x);

    dragging = true;

    dragStartX = event.getScreenX();

    originalX = getX();
    originalWidth = getWidth();

    originalStartTime = startTime;
    originalDuration = duration;
    originalSourceOffset = sourceOffset;

    repaint();
}

void TimelineClip::mouseDrag(const juce::MouseEvent& event)
{
    if (!dragging)
        return;

    const int deltaX =
        event.getScreenX() - dragStartX;

    const double deltaSeconds =
        static_cast<double>(deltaX) / pixelsPerSecond;

    if (activeResizeEdge == ResizeEdge::None)
    {
        const double newStartTime = juce::jmax(
            0.0,
            originalStartTime + deltaSeconds
        );

        setStartTime(newStartTime);

        if (onMoved)
            onMoved(this, newStartTime);
    }
    else if (activeResizeEdge == ResizeEdge::Right)
    {
        const double newDuration = juce::jmax(
            0.01,
            originalDuration + deltaSeconds
        );

        setDuration(newDuration);

        if (onResized)
        {
            onResized(
                this,
                originalStartTime,
                newDuration
            );
        }
    }
    else if (activeResizeEdge == ResizeEdge::Left)
    {
        // Clamp the applied delta so the start time, the
        // duration and the source offset all stop together:
        // neither the start nor the offset may go below zero,
        // and the duration may not go below its 0.01 floor.
        const double minimumDelta =
            -juce::jmin(originalStartTime, originalSourceOffset);

        const double maximumDelta =
            originalDuration - 0.01;

        const double actualDelta = juce::jlimit(
            minimumDelta,
            maximumDelta,
            deltaSeconds
        );

        const double newStartTime =
            originalStartTime + actualDelta;

        const double newDuration =
            originalDuration - actualDelta;

        const double newSourceOffset =
            originalSourceOffset + actualDelta;

        setStartTime(newStartTime);
        setDuration(newDuration);
        setSourceOffset(newSourceOffset);

        if (onResized)
        {
            onResized(
                this,
                newStartTime,
                newDuration
            );
        }
    }
}

void TimelineClip::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);

    dragging = false;
    activeResizeEdge = ResizeEdge::None;
}

void TimelineClip::mouseMove(const juce::MouseEvent& event)
{
    switch (getResizeEdge(event.x))
    {
        case ResizeEdge::Left:
        case ResizeEdge::Right:
            setMouseCursor(
                juce::MouseCursor::LeftRightResizeCursor);
            break;

        case ResizeEdge::None:
        default:
            setMouseCursor(juce::MouseCursor::NormalCursor);
            break;
    }
}

TimelineClip::ResizeEdge TimelineClip::getResizeEdge(int x) const
{
    if (x <= resizeHandleWidth)
        return ResizeEdge::Left;

    if (x >= getWidth() - resizeHandleWidth)
        return ResizeEdge::Right;

    return ResizeEdge::None;
}

void TimelineClip::updateWaveformAppearance()
{
    const auto base = muted
        ? clipColour.withMultipliedSaturation(0.25f)
        : clipColour;

    waveformDisplay.setWaveformColour(
        base.withMultipliedBrightness(1.6f));

    waveformDisplay.setBackgroundColour(
        base.withMultipliedBrightness(0.3f));
}
