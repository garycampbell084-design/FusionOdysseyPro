#include "TrackManager.h"

TrackManager::TrackManager()
{
}

// Add a new track
DAWTrack& TrackManager::addTrack(
    TrackType type,
    const juce::String& name)
{
    DAWTrack track;

    track.id = juce::Uuid();
    track.name = name;
    track.type = type;

    switch (type)
    {
        case TrackType::Audio:
            track.colour = juce::Colours::cornflowerblue;
            break;

        case TrackType::MIDI:
            track.colour = juce::Colours::mediumseagreen;
            break;

        case TrackType::Instrument:
            track.colour = juce::Colours::mediumpurple;
            break;
    }

    tracks.push_back(std::move(track));

    return tracks.back();
}

// Remove a track
bool TrackManager::removeTrack(
    const juce::Uuid& trackID)
{
    auto iterator = std::find_if(
        tracks.begin(),
        tracks.end(),
        [&trackID](const DAWTrack& track)
        {
            return track.id == trackID;
        }
    );

    if (iterator == tracks.end())
        return false;

    tracks.erase(iterator);

    return true;
}

// Find a track
DAWTrack* TrackManager::getTrack(
    const juce::Uuid& trackID)
{
    for (auto& track : tracks)
    {
        if (track.id == trackID)
            return &track;
    }

    return nullptr;
}

const DAWTrack* TrackManager::getTrack(
    const juce::Uuid& trackID) const
{
    for (const auto& track : tracks)
    {
        if (track.id == trackID)
            return &track;
    }

    return nullptr;
}

// Get track by position
DAWTrack* TrackManager::getTrackAt(int index)
{
    if (index < 0 ||
        index >= static_cast<int>(tracks.size()))
        return nullptr;

    return &tracks[static_cast<size_t>(index)];
}

// Track count
int TrackManager::getNumTracks() const
{
    return static_cast<int>(tracks.size());
}

// Clear all tracks
void TrackManager::clearTracks()
{
    tracks.clear();
}

// Volume control
void TrackManager::setTrackVolume(
    const juce::Uuid& trackID,
    float volume)
{
    if (auto* track = getTrack(trackID))
    {
        track->volume = juce::jlimit(
            0.0f,
            2.0f,
            volume
        );
    }
}

// Pan control
void TrackManager::setTrackPan(
    const juce::Uuid& trackID,
    float pan)
{
    if (auto* track = getTrack(trackID))
    {
        track->pan = juce::jlimit(
            -1.0f,
            1.0f,
            pan
        );
    }
}

// Mute control
void TrackManager::setTrackMute(
    const juce::Uuid& trackID,
    bool muted)
{
    if (auto* track = getTrack(trackID))
        track->muted = muted;
}

// Solo control
void TrackManager::setTrackSolo(
    const juce::Uuid& trackID,
    bool solo)
{
    if (auto* track = getTrack(trackID))
        track->solo = solo;
}

// Record-arm control
void TrackManager::setTrackArmed(
    const juce::Uuid& trackID,
    bool armed)
{
    if (auto* track = getTrack(trackID))
        track->armed = armed;
}

// Check whether any track is soloed
bool TrackManager::hasSoloTrack() const
{
    return std::any_of(
        tracks.begin(),
        tracks.end(),
        [](const DAWTrack& track)
        {
            return track.solo;
        }
    );
}

// Return all tracks
const std::vector<DAWTrack>&
TrackManager::getTracks() const
{
    return tracks;
}
