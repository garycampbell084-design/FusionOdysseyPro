#include "RecordingArrangementIntegration.h"

RecordingArrangementIntegration::RecordingArrangementIntegration(
    RecordingEngine& engine,
    AdvancedRecordingManager& manager,
    CompingEngine& comping,
    TimelineClipArrangement& arrangement,
    ArrangementPlaybackBridge& bridge)
    : recordingEngine(engine),
      recordingManager(manager),
      compingEngine(comping),
      timelineArrangement(arrangement),
      playbackBridge(bridge)
{
}

//==============================================================================
// Take flow
//==============================================================================

juce::String RecordingArrangementIntegration::recordTakeFinished(
    const juce::File& takeFile,
    const juce::String& trackId,
    double startSeconds,
    double durationSeconds)
{
    lastError.clear();

    if (trackId.isEmpty())
    {
        lastError = "A take needs a track id.";
        return {};
    }

    if (!takeFile.existsAsFile())
    {
        lastError =
            "Take file does not exist: " +
            takeFile.getFullPathName();

        return {};
    }

    if (startSeconds < 0.0 || durationSeconds <= 0.0)
    {
        lastError = "Invalid take position or duration.";
        return {};
    }

    // 1. Register the take (punch / loop bookkeeping lives here).
    const juce::String takeId = recordingManager.addTake(
        trackId, takeFile, startSeconds, durationSeconds);

    if (takeId.isEmpty())
    {
        lastError = "The recording manager rejected the take.";
        return {};
    }

    // 2. One comp segment spanning the take.
    if (!compingEngine.addSegment(
            takeId,
            takeFile,
            startSeconds,
            startSeconds + durationSeconds,
            0.0))
    {
        lastError = "Could not create the comp segment.";
        return {};
    }

    // 3. A timeline clip on the track's lane.
    const int laneIndex = getOrCreateLane(trackId);

    auto* clip =
        timelineArrangement.importAudioFile(laneIndex, takeFile);

    if (clip == nullptr)
    {
        lastError = "Could not create the timeline clip.";
        return {};
    }

    int takeNumber = 0;

    for (const auto& take : recordingManager.getAllTakes())
        if (take.id == takeId)
            takeNumber = take.takeNumber;

    clip->setClipName(
        "Take " + juce::String(takeNumber) + " - " +
        takeFile.getFileNameWithoutExtension()
    );

    clip->setStartTime(startSeconds);
    clip->setDuration(durationSeconds);
    clip->setSourceOffset(0.0);

    clipIdForTrack[trackId] = clip->getClipId();

    // 4. Refresh what the playback engine will play.
    if (!refreshPlayback())
        return {};

    return takeId;
}

juce::String
RecordingArrangementIntegration::recordTakeFinishedFromRecorder(
    const juce::String& trackId,
    double startSeconds,
    double durationSeconds)
{
    if (recordingEngine.isRecording())
    {
        lastError = "The recorder is still running.";
        return {};
    }

    return recordTakeFinished(
        recordingEngine.getRecordingFile(),
        trackId,
        startSeconds,
        durationSeconds
    );
}

bool RecordingArrangementIntegration::selectTake(
    const juce::String& takeId)
{
    lastError.clear();

    AdvancedRecordingManager::Take chosen;
    bool found = false;

    for (const auto& take : recordingManager.getAllTakes())
    {
        if (take.id == takeId)
        {
            chosen = take;
            found = true;
            break;
        }
    }

    if (!found)
    {
        lastError = "Take not found.";
        return false;
    }

    if (!recordingManager.selectTake(takeId))
    {
        lastError = "The recording manager rejected the selection.";
        return false;
    }

    // Rebuild this track's comp: drop every segment that points at
    // one of the track's takes, then add the chosen take's segment.
    auto trackTakes =
        recordingManager.getTakesForTrack(chosen.trackId);

    for (const auto& segment : compingEngine.getSegments())
    {
        for (const auto& take : trackTakes)
        {
            if (segment.takeId == take.id)
            {
                compingEngine.removeSegment(segment.id);
                break;
            }
        }
    }

    if (!compingEngine.addSegment(
            chosen.id,
            chosen.audioFile,
            chosen.startSeconds,
            chosen.startSeconds + chosen.durationSeconds,
            0.0))
    {
        lastError = "Could not create the comp segment.";
        return false;
    }

    // Point the track's timeline clip at the chosen take.
    const auto clipIt = clipIdForTrack.find(chosen.trackId);

    if (clipIt != clipIdForTrack.end())
    {
        auto* clip = timelineArrangement.getClipManager()
                         .getClip(clipIt->second);

        if (clip != nullptr)
        {
            if (!clip->loadAudioFile(chosen.audioFile))
            {
                lastError =
                    "Could not load the selected take's audio.";

                return false;
            }

            clip->setClipName(
                "Take " + juce::String(chosen.takeNumber) +
                " - " +
                chosen.audioFile.getFileNameWithoutExtension()
            );

            clip->setStartTime(chosen.startSeconds);
            clip->setDuration(chosen.durationSeconds);
            clip->setSourceOffset(0.0);
        }
    }

    return refreshPlayback();
}

bool RecordingArrangementIntegration::isRecording() const
{
    return recordingEngine.isRecording();
}

int RecordingArrangementIntegration::getTakeCount(
    const juce::String& trackId) const
{
    return static_cast<int>(
        recordingManager.getTakesForTrack(trackId).size());
}

int RecordingArrangementIntegration::getSegmentCount() const
{
    return static_cast<int>(compingEngine.getSegments().size());
}

int RecordingArrangementIntegration::
    getLoadedPlaybackClipCount() const
{
    return playbackBridge.getLoadedClipCount();
}

juce::String RecordingArrangementIntegration::getClipIdForTrack(
    const juce::String& trackId) const
{
    const auto it = clipIdForTrack.find(trackId);

    return it != clipIdForTrack.end() ? it->second : juce::String();
}

int RecordingArrangementIntegration::getLaneIndexForTrack(
    const juce::String& trackId) const
{
    const auto it = laneIndexForTrack.find(trackId);

    return it != laneIndexForTrack.end() ? it->second : -1;
}

//==============================================================================
// Punch and loop
//==============================================================================

void RecordingArrangementIntegration::setPunchIn(double seconds)
{
    recordingManager.setPunchIn(seconds);
}

void RecordingArrangementIntegration::setPunchOut(double seconds)
{
    recordingManager.setPunchOut(seconds);
}

void RecordingArrangementIntegration::enablePunchRecording(
    bool enabled)
{
    recordingManager.enablePunchRecording(enabled);
}

bool RecordingArrangementIntegration::isPunchActive(
    double playheadSeconds) const
{
    return recordingManager.isPunchActive(playheadSeconds);
}

void RecordingArrangementIntegration::setLoopRange(
    double startSeconds,
    double endSeconds)
{
    recordingManager.setLoopRange(startSeconds, endSeconds);
}

void RecordingArrangementIntegration::enableLoopRecording(
    bool enabled)
{
    recordingManager.enableLoopRecording(enabled);
}

bool RecordingArrangementIntegration::isLoopEnabled() const
{
    return recordingManager.isLoopEnabled();
}

juce::String RecordingArrangementIntegration::getLastError() const
{
    return lastError;
}

//==============================================================================
// Helpers
//==============================================================================

int RecordingArrangementIntegration::getOrCreateLane(
    const juce::String& trackId)
{
    const auto it = laneIndexForTrack.find(trackId);

    if (it != laneIndexForTrack.end())
        return it->second;

    const int laneIndex = timelineArrangement.getNumLanes();

    timelineArrangement.addAudioLane(trackId);

    laneIndexForTrack[trackId] = laneIndex;

    return laneIndex;
}

bool RecordingArrangementIntegration::refreshPlayback()
{
    if (!playbackBridge.rebuildPlaybackClips())
    {
        lastError = playbackBridge.getLastError();
        return false;
    }

    return true;
}
