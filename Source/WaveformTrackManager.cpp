#include "WaveformTrackManager.h"
#include <algorithm>

WaveformTrackManager::WaveformTrackManager() = default;

WaveformTrackManager::~WaveformTrackManager()
{
    clear();
}

// Internal track creation.

WaveformTrack* WaveformTrackManager::createTrack(
    const juce::String& name,
    WaveformTrack::TrackType type
)
{
    auto entry = std::make_unique<TrackEntry>();

    entry->id = juce::Uuid().toString();

    entry->track = std::make_unique<WaveformTrack>(
        name,
        type
    );

    WaveformTrack* result = entry->track.get();

    tracks.push_back(std::move(*entry));

    if (selectedTrackId.isEmpty())
        selectedTrackId = tracks.back().id;

    ++nextTrackNumber;

    return result;
}

// Audio track.

WaveformTrack* WaveformTrackManager::addAudioTrack(
    const juce::String& name
)
{
    juce::String actualName = name;

    if (name == "Audio Track")
        actualName += " " + juce::String(nextTrackNumber);

    return createTrack(
        actualName,
        WaveformTrack::TrackType::Audio
    );
}

// MIDI track.

WaveformTrack* WaveformTrackManager::addMidiTrack(
    const juce::String& name
)
{
    juce::String actualName = name;

    if (name == "MIDI Track")
        actualName += " " + juce::String(nextTrackNumber);

    return createTrack(
        actualName,
        WaveformTrack::TrackType::MIDI
    );
}

// Instrument track.

WaveformTrack* WaveformTrackManager::addInstrumentTrack(
    const juce::String& name
)
{
    juce::String actualName = name;

    if (name == "Instrument Track")
        actualName += " " + juce::String(nextTrackNumber);

    return createTrack(
        actualName,
        WaveformTrack::TrackType::Instrument
    );
}

// Remove one track.

bool WaveformTrackManager::removeTrack(
    const juce::String& trackId
)
{
    auto it = std::find_if(
        tracks.begin(),
        tracks.end(),
        [&trackId](const TrackEntry& entry)
        {
            return entry.id == trackId;
        }
    );

    if (it == tracks.end())
        return false;

    const bool wasSelected =
        selectedTrackId == trackId;

    tracks.erase(it);

    if (wasSelected)
    {
        selectedTrackId = tracks.empty()
            ? juce::String()
            : tracks.front().id;
    }

    return true;
}

// Remove every track.

void WaveformTrackManager::removeAllTracks()
{
    tracks.clear();
    selectedTrackId.clear();
    nextTrackNumber = 1;
}

// Track lookup by ID.

WaveformTrack* WaveformTrackManager::getTrack(
    const juce::String& trackId
)
{
    auto it = std::find_if(
        tracks.begin(),
        tracks.end(),
        [&trackId](const TrackEntry& entry)
        {
            return entry.id == trackId;
        }
    );

    if (it == tracks.end())
        return nullptr;

    return it->track.get();
}

// Track lookup by index.

WaveformTrack* WaveformTrackManager::getTrackByIndex(
    int index
)
{
    if (index < 0 ||
        index >= static_cast<int>(tracks.size()))
    {
        return nullptr;
    }

    return tracks[static_cast<size_t>(index)].track.get();
}

// Track count.

int WaveformTrackManager::getNumTracks() const
{
    return static_cast<int>(tracks.size());
}

// Move a track.

bool WaveformTrackManager::moveTrack(
    int fromIndex,
    int toIndex
)
{
    const int count = getNumTracks();

    if (fromIndex < 0 || fromIndex >= count ||
        toIndex < 0 || toIndex >= count)
    {
        return false;
    }

    if (fromIndex == toIndex)
        return true;

    TrackEntry movingEntry =
        std::move(tracks[static_cast<size_t>(fromIndex)]);

    tracks.erase(
        tracks.begin() + fromIndex
    );

    tracks.insert(
        tracks.begin() + toIndex,
        std::move(movingEntry)
    );

    return true;
}

// Retrieve track ID.

juce::String WaveformTrackManager::getTrackId(
    const WaveformTrack* track
) const
{
    if (track == nullptr)
        return {};

    for (const auto& entry : tracks)
    {
        if (entry.track.get() == track)
            return entry.id;
    }

    return {};
}

// Get all track pointers.

std::vector<WaveformTrack*>
WaveformTrackManager::getAllTracks() const
{
    std::vector<WaveformTrack*> result;

    result.reserve(tracks.size());

    for (const auto& entry : tracks)
        result.push_back(entry.track.get());

    return result;
}

// Track selection.

void WaveformTrackManager::setSelectedTrack(
    const juce::String& trackId
)
{
    if (getTrack(trackId) != nullptr)
        selectedTrackId = trackId;
}

juce::String WaveformTrackManager::getSelectedTrackId() const
{
    return selectedTrackId;
}

// Global mute.

void WaveformTrackManager::setAllTracksMuted(bool shouldMute)
{
    for (auto& entry : tracks)
        entry.track->setMuted(shouldMute);
}

// Global solo.

void WaveformTrackManager::setAllTracksSolo(bool shouldSolo)
{
    for (auto& entry : tracks)
        entry.track->setSolo(shouldSolo);
}

void WaveformTrackManager::clearAllSolo()
{
    setAllTracksSolo(false);
}

// Check solo status.

bool WaveformTrackManager::hasSoloTrack() const
{
    for (const auto& entry : tracks)
    {
        if (entry.track->isSolo())
            return true;
    }

    return false;
}

// Clear project tracks.

void WaveformTrackManager::clear()
{
    removeAllTracks();
}
