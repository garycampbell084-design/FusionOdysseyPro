#pragma once

#include <JuceHeader.h>

class TimelineRuler : public juce::Component
{
public:
    TimelineRuler();
    ~TimelineRuler() override;

    // Tempo.
    void setTempo(double bpm);
    double getTempo() const;

    // Time signature.
    void setTimeSignature(
        int numerator,
        int denominator
    );

    int getTimeSignatureNumerator() const;
    int getTimeSignatureDenominator() const;

    // Timeline scale.
    void setPixelsPerSecond(double pixels);
    double getPixelsPerSecond() const;

    void setTimelineStart(double seconds);
    double getTimelineStart() const;

    // Display settings.
    void setRulerHeight(int height);
    int getRulerHeight() const;

    void setShowSeconds(bool shouldShow);
    void setShowBarsAndBeats(bool shouldShow);

    // Position conversion.
    double getTimeAtPosition(int x) const;
    int getPositionAtTime(double seconds) const;

    // Callback.
    std::function<void(double)> onPositionSelected;

    void paint(juce::Graphics& g) override;

    void mouseDown(
        const juce::MouseEvent& event
    ) override;

    void mouseDrag(
        const juce::MouseEvent& event
    ) override;

private:
    double tempo = 120.0;

    int timeSignatureNumerator = 4;
    int timeSignatureDenominator = 4;

    double pixelsPerSecond = 100.0;
    double timelineStart = 0.0;

    int rulerHeight = 32;

    bool showSeconds = true;
    bool showBarsAndBeats = true;

    double getSecondsPerBeat() const;
    double getSecondsPerBar() const;

    void drawBeatGrid(
        juce::Graphics& g,
        juce::Rectangle<int> bounds
    );

    void drawBarNumbers(
        juce::Graphics& g,
        juce::Rectangle<int> bounds
    );

    void drawTimeMarkers(
        juce::Graphics& g,
        juce::Rectangle<int> bounds
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TimelineRuler
    )
};
