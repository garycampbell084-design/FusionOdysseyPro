#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>
#include <functional>

#include "TimelineClipManager.h"
#include "TimelineClipLane.h"
#include "TimelineRuler.h"

class TimelineClipArrangement
    : public juce::Component,
      public juce::ScrollBar::Listener
{
public:
    TimelineClipArrangement();
    ~TimelineClipArrangement() override;

    // Lane creation.
    TimelineClipLane* addAudioLane(
        const juce::String& name = "Audio Lane"
    );

    TimelineClipLane* addMidiLane(
        const juce::String& name = "MIDI Lane"
    );

    bool removeLane(int index);
    void removeAllLanes();

    // Clip creation.
    TimelineClip* addAudioClip(
        int laneIndex,
        const juce::String& name = "Audio Clip"
    );

    TimelineClip* addMidiClip(
        int laneIndex,
        const juce::String& name = "MIDI Clip"
    );

    TimelineClip* importAudioFile(
        int laneIndex,
        const juce::File& audioFile
    );

    bool removeClip(const juce::String& clipId);

    // Access.
    TimelineClipLane* getLane(int index);
    int getNumLanes() const;

    TimelineClipManager& getClipManager();
    TimelineRuler& getTimelineRuler();

    // Tempo and meter.
    void setTempo(double bpm);
    double getTempo() const;

    void setTimeSignature(
        int numerator,
        int denominator
    );

    // Timeline controls.
    void setPixelsPerSecond(double pixels);
    double getPixelsPerSecond() const;

    void setTimelineStart(double seconds);
    double getTimelineStart() const;

    void setLaneHeight(int height);
    int getLaneHeight() const;

    void zoomIn();
    void zoomOut();
    void resetZoom();

    // Playhead.
    void setPlayheadPosition(double seconds);
    double getPlayheadPosition() const;

    std::function<void(double)> onPlayheadChanged;

    // Selection.
    TimelineClip* getSelectedClip() const;
    void clearSelection();

    // Project information.
    double getProjectDuration() const;

    // Layout.
    void refreshLayout();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void scrollBarMoved(
        juce::ScrollBar* scrollBar,
        double newRangeStart
    ) override;

private:
    TimelineClipManager clipManager;

    std::vector<std::unique_ptr<TimelineClipLane>> lanes;

    TimelineRuler timelineRuler;

    juce::Viewport viewport;
    juce::Component laneContainer;

    double pixelsPerSecond = 100.0;
    double timelineStart = 0.0;
    double playheadPosition = 0.0;

    int laneHeight = 100;
    int rulerHeight = 32;
    int minimumLaneWidth = 1200;

    void updateContainerSize();
    void updatePlayheadDisplay();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TimelineClipArrangement
    )
};
