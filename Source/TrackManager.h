#pragma once

#include <JuceHeader.h>
#include <vector>
#include <memory>

enum class TrackType
{
    Audio,
    MIDI,
    Instrument
};

struct DAWTrack
{
    juce::Uuid id;
    juce::String name;
    TrackType type = TrackType::Audio;

    float volume = 1.0f;
    float pan = 0.0f;

    bool muted = false;
    bool solo = false;
    bool armed = false;

    // The I/O Setup input path this track records from
    // (Completion Item 2). Empty means the multitrack recorder
    // auto-assigns the next unused active input path at record
    // time. Persisted by ProjectManager as "inputPath" (added
    // additively - older project files simply leave it empty).
    juce::String inputPathName;

    juce::Colour colour =
        juce::Colours::cornflowerblue;
};

class TrackManager
{
public:
    TrackManager();

    DAWTrack& addTrack(
        TrackType type,
        const juce::String& name
    );

    bool removeTrack(const juce::Uuid& trackID);

    DAWTrack* getTrack(const juce::Uuid& trackID);

    const DAWTrack* getTrack(
        const juce::Uuid& trackID
    ) const;

    DAWTrack* getTrackAt(int index);

    int getNumTracks() const;

    void clearTracks();

    void setTrackVolume(
        const juce::Uuid& trackID,
        float volume
    );

    void setTrackPan(
        const juce::Uuid& trackID,
        float pan
    );

    void setTrackMute(
        const juce::Uuid& trackID,
        bool muted
    );

    void setTrackSolo(
        const juce::Uuid& trackID,
        bool solo
    );

    void setTrackArmed(
        const juce::Uuid& trackID,
        bool armed
    );

    bool hasSoloTrack() const;

    const std::vector<DAWTrack>& getTracks() const;

private:
    std::vector<DAWTrack> tracks;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TrackManager
    )
};
