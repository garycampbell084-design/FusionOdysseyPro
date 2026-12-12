#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>

#include "WaveformTrackManager.h"

class ArrangementView : public juce::Component,
                        public juce::ScrollBar::Listener
{
public:
    ArrangementView();
    ~ArrangementView() override;

    // Track management.
    void addTrack(WaveformTrack* track);
    void removeTrack(WaveformTrack* track);
    void clearTracks();

    // Timeline settings.
    void setTempo(double bpm);
    double getTempo() const;

    void setTimeSignature(int numerator, int denominator);

    void setPixelsPerSecond(double pixels);
    double getPixelsPerSecond() const;

    void setTimelineLength(double seconds);
    double getTimelineLength() const;

    // Playhead.
    void setPlayheadPosition(double seconds);
    double getPlayheadPosition() const;

    // Timeline navigation.
    void setHorizontalZoom(double zoom);
    void zoomIn();
    void zoomOut();
    void scrollToStart();

    // Track layout.
    void setTrackHeight(int height);
    void refreshTrackLayout();

    // Editing callbacks.
    std::function<void(double)> onPlayheadChanged;
    std::function<void(WaveformTrack*)> onTrackSelected;

    // Component methods.
    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseWheelMove(
        const juce::MouseEvent& event,
        const juce::MouseWheelDetails& wheel
    ) override;

    void scrollBarMoved(
        juce::ScrollBar* scrollBar,
        double newRangeStart
    ) override;

private:
    juce::OwnedArray<WaveformTrack> ownedTracks;

    std::vector<WaveformTrack*> trackPointers;

    juce::Viewport viewport;

    juce::Component trackContainer;

    juce::ScrollBar horizontalScrollBar { false };

    double tempo = 120.0;

    int timeSignatureNumerator = 4;
    int timeSignatureDenominator = 4;

    double pixelsPerSecond = 100.0;

    double timelineLength = 300.0;

    double playheadPosition = 0.0;

    double horizontalZoom = 1.0;

    int trackHeight = 100;

    int timelineHeaderHeight = 30;

    int trackHeaderWidth = 220;

    bool draggingPlayhead = false;

    WaveformTrack* selectedTrack = nullptr;

    void drawTimelineHeader(juce::Graphics& g);

    void drawBeatGrid(juce::Graphics& g);

    void drawPlayhead(juce::Graphics& g);

    void updateTimelineSize();

    void updateScrollBar();

    void updatePlayheadFromMouse(int mouseX);

    int getTimelineX(double seconds) const;

    double getTimeFromX(int x) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ArrangementView
    )
};
