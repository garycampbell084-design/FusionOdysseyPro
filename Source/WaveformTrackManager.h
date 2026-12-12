#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>

#include "WaveformTrack.h"

class WaveformTrackManager
{
public:
    WaveformTrackManager();
    ~WaveformTrackManager();

    // Track creation.
    WaveformTrack* addAudioTrack(
        const juce::String& name = "Audio Track"
    );

    WaveformTrack* addMidiTrack(
        const juce::String& name = "MIDI Track"
    );

    WaveformTrack* addInstrumentTrack(
        const juce::String& name = "Instrument Track"
    );

    // Track removal.
    bool removeTrack(const juce::String& trackId);
    void removeAllTracks();

    // Track lookup.
    WaveformTrack* getTrack(const juce::String& trackId);
    WaveformTrack* getTrackByIndex(int index);

    int getNumTracks() const;

    // Track ordering.
    bool moveTrack(int fromIndex, int toIndex);

    // Track identification.
    juce::String getTrackId(
        const WaveformTrack* track
    ) const;

    // Track access.
    std::vector<WaveformTrack*> getAllTracks() const;

    // Track selection.
    void setSelectedTrack(const juce::String& trackId);
    juce::String getSelectedTrackId() const;

    // Global track operations.
    void setAllTracksMuted(bool muted);
    void setAllTracksSolo(bool solo);
    void clearAllSolo();

    // Solo management.
    bool hasSoloTrack() const;

    // Project management.
    void clear();

private:
    struct TrackEntry
    {
        juce::String id;

        std::unique_ptr<WaveformTrack> track;
    };

    std::vector<TrackEntry> tracks;

    juce::String selectedTrackId;

    int nextTrackNumber = 1;

    WaveformTrack* createTrack(
        const juce::String& name,
        WaveformTrack::TrackType type
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        WaveformTrackManager
    )
};
