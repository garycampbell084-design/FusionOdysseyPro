#pragma once

#include <JuceHeader.h>
#include <functional>
#include "WaveformDisplay.h"

class TimelineClip : public juce::Component
{
public:
    enum class ClipType
    {
        Audio,
        MIDI
    };

    enum class ResizeEdge
    {
        None,
        Left,
        Right
    };

    explicit TimelineClip(
        const juce::String& clipName,
        ClipType type = ClipType::Audio
    );

    ~TimelineClip() override;

    juce::String getClipId() const;
    juce::String getClipName() const;
    void setClipName(const juce::String& name);

    bool loadAudioFile(const juce::File& file);
    juce::File getSourceFile() const;

    void setStartTime(double seconds);
    double getStartTime() const;

    void setDuration(double seconds);
    double getDuration() const;

    void setSourceOffset(double seconds);
    double getSourceOffset() const;

    void setClipGain(float gain);
    float getClipGain() const;

    void setMuted(bool shouldMute);
    bool isMuted() const;

    void setSelected(bool shouldSelect);
    bool isSelected() const;

    void setClipColour(juce::Colour colour);
    juce::Colour getClipColour() const;

    void setFadeIn(double seconds);
    void setFadeOut(double seconds);

    double getFadeIn() const;
    double getFadeOut() const;

    ClipType getClipType() const;

    WaveformDisplay& getWaveformDisplay();

    // Timeline scaling.
    void setPixelsPerSecond(double pixels);

    std::function<void(TimelineClip*)> onSelected;

    std::function<void(TimelineClip*, double)> onMoved;

    std::function<void(
        TimelineClip*,
        double,
        double
    )> onResized;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;

private:
    juce::String clipId;
    juce::String clipName;

    ClipType clipType;

    juce::File sourceFile;

    double startTime = 0.0;
    double duration = 5.0;
    double sourceOffset = 0.0;

    double pixelsPerSecond = 100.0;

    double fadeIn = 0.0;
    double fadeOut = 0.0;

    float clipGain = 1.0f;

    bool muted = false;
    bool selected = false;

    juce::Colour clipColour =
        juce::Colour::fromRGB(45, 145, 195);

    WaveformDisplay waveformDisplay;

    ResizeEdge activeResizeEdge = ResizeEdge::None;

    bool dragging = false;

    int dragStartX = 0;
    int originalX = 0;
    int originalWidth = 0;

    double originalStartTime = 0.0;
    double originalDuration = 0.0;
    double originalSourceOffset = 0.0;

    static constexpr int resizeHandleWidth = 8;

    ResizeEdge getResizeEdge(int x) const;

    void updateWaveformAppearance();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TimelineClip
    )
};
