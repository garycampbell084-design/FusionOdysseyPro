#pragma once

#include <JuceHeader.h>
#include "WaveformDisplay.h"

class WaveformTrack : public juce::Component
{
public:
    enum class TrackType
    {
        Audio,
        MIDI,
        Instrument
    };

    explicit WaveformTrack(
        const juce::String& trackName,
        TrackType type = TrackType::Audio
    );

    ~WaveformTrack() override;

    // Track identification.
    void setTrackName(const juce::String& name);
    juce::String getTrackName() const;

    void setTrackType(TrackType type);
    TrackType getTrackType() const;

    // Track controls.
    void setMuted(bool shouldMute);
    bool isMuted() const;

    void setSolo(bool shouldSolo);
    bool isSolo() const;

    void setRecordArmed(bool shouldArm);
    bool isRecordArmed() const;

    void setTrackVolume(float volume);
    float getTrackVolume() const;

    void setTrackPan(float pan);
    float getTrackPan() const;

    // Waveform operations.
    bool loadAudioFile(const juce::File& audioFile);
    void clearAudio();

    WaveformDisplay& getWaveformDisplay();

    // Track appearance.
    void setTrackColour(juce::Colour colour);
    void setTrackHeight(int height);
    int getTrackHeight() const;

    // User interaction callbacks.
    std::function<void(bool)> onMuteChanged;
    std::function<void(bool)> onSoloChanged;
    std::function<void(bool)> onRecordArmChanged;
    std::function<void(float)> onVolumeChanged;
    std::function<void(float)> onPanChanged;

    // Component drawing.
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::String trackName;
    TrackType trackType;

    bool muted = false;
    bool solo = false;
    bool recordArmed = false;

    float trackVolume = 1.0f;
    float trackPan = 0.0f;

    int trackHeight = 100;

    juce::Colour trackColour =
        juce::Colour::fromRGB(55, 125, 190);

    juce::Label nameLabel;

    juce::TextButton muteButton { "M" };
    juce::TextButton soloButton { "S" };
    juce::TextButton recordButton { "R" };

    juce::Slider volumeSlider;
    juce::Slider panSlider;

    WaveformDisplay waveformDisplay;

    void updateControlAppearance();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformTrack)
};
