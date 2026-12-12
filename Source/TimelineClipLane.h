#pragma once

#include <JuceHeader.h>
#include <vector>
#include <functional>

#include "TimelineClip.h"

class TimelineClipLane : public juce::Component
{
public:
    TimelineClipLane();
    ~TimelineClipLane() override;

    // Clip management.
    void addClip(TimelineClip* clip);
    void removeClip(TimelineClip* clip);
    void clearClips();

    // Core Integration: read-only access to the lane's clips so
    // the playback bridge can map each clip to its lane (mixer
    // channel) index.
    const std::vector<TimelineClip*>& getClips() const
    {
        return clips;
    }

    // Timeline settings.
    void setPixelsPerSecond(double pixels);
    double getPixelsPerSecond() const;

    void setTimelineStart(double seconds);
    double getTimelineStart() const;

    void setLaneHeight(int height);
    int getLaneHeight() const;

    // Clip layout.
    void refreshClipLayout();
    void updateClipPosition(TimelineClip* clip);

    // Selection.
    void selectClip(TimelineClip* clip);
    TimelineClip* getSelectedClip() const;

    // Track controls.
    void setLaneName(const juce::String& name);
    juce::String getLaneName() const;

    void setLaneColour(juce::Colour colour);
    juce::Colour getLaneColour() const;

    // Callbacks.
    std::function<void(TimelineClip*)> onClipSelected;
    std::function<void(TimelineClip*, double)> onClipMoved;
    std::function<void(TimelineClip*, double, double)> onClipResized;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    std::vector<TimelineClip*> clips;

    TimelineClip* selectedClip = nullptr;

    juce::String laneName = "Audio Lane";

    juce::Colour laneColour =
        juce::Colour::fromRGB(45, 55, 68);

    double pixelsPerSecond = 100.0;
    double timelineStart = 0.0;

    int laneHeight = 100;

    void connectClipCallbacks(TimelineClip* clip);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TimelineClipLane
    )
};
