#pragma once

#include <JuceHeader.h>
#include <map>

#include "RecordingEngine.h"
#include "AdvancedProduction.h" // AdvancedRecordingManager, CompingEngine
#include "TimelineClipArrangement.h"
#include "ArrangementPlaybackBridge.h"

//==============================================================================
// FusionDAW - RecordingArrangementIntegration (Step 49)
//
// Connects the recording side of the DAW at the file / bookkeeping
// level:
//
//   RecordingEngine (writes the take file)
//       -> AdvancedRecordingManager (take registry, punch and loop)
//       -> CompingEngine (one comp segment per take)
//       -> TimelineClipArrangement (a clip on the track's lane)
//       -> ArrangementPlaybackBridge (playback clips rebuilt)
//
// recordTakeFinished() is called after the RecordingEngine has
// stopped and its file is final. This class does not touch the audio
// callback and does not move audio data; punch-in / punch-out and
// loop settings are forwarded to the AdvancedRecordingManager, whose
// isPunchActive() the record path consults while capturing.
//
// Each track id gets its own arrangement lane, created on first use,
// and the integration remembers which timeline clip belongs to which
// track so selectTake() can point that clip at the chosen take.
//==============================================================================

class RecordingArrangementIntegration
{
public:
    RecordingArrangementIntegration(
        RecordingEngine& recordingEngine,
        AdvancedRecordingManager& recordingManager,
        CompingEngine& compingEngine,
        TimelineClipArrangement& arrangement,
        ArrangementPlaybackBridge& playbackBridge
    );

    //==========================================================================
    // Take flow

    // Registers a finished recording. Returns the new take id, or an
    // empty string on failure (see getLastError()).
    juce::String recordTakeFinished(
        const juce::File& takeFile,
        const juce::String& trackId,
        double startSeconds,
        double durationSeconds
    );

    // Same, taking the file from the RecordingEngine's last take.
    juce::String recordTakeFinishedFromRecorder(
        const juce::String& trackId,
        double startSeconds,
        double durationSeconds
    );

    // Makes a take the selected one for its track: updates the take
    // registry, rebuilds the track's comp segment around it, points
    // the track's timeline clip at its file and refreshes playback.
    bool selectTake(const juce::String& takeId);

    bool isRecording() const;

    int getTakeCount(const juce::String& trackId) const;
    int getSegmentCount() const;
    int getLoadedPlaybackClipCount() const;

    juce::String getClipIdForTrack(
        const juce::String& trackId) const;

    // Core Integration: the timeline lane index a track's takes
    // land on - which is also its ProfessionalMixer channel in
    // the integrated path - or -1 when the track has no lane yet.
    int getLaneIndexForTrack(
        const juce::String& trackId) const;

    //==========================================================================
    // Punch and loop (forwarded to AdvancedRecordingManager)

    void setPunchIn(double seconds);
    void setPunchOut(double seconds);
    void enablePunchRecording(bool enabled);
    bool isPunchActive(double playheadSeconds) const;

    void setLoopRange(double startSeconds, double endSeconds);
    void enableLoopRecording(bool enabled);
    bool isLoopEnabled() const;

    juce::String getLastError() const;

private:
    RecordingEngine& recordingEngine;
    AdvancedRecordingManager& recordingManager;
    CompingEngine& compingEngine;
    TimelineClipArrangement& timelineArrangement;
    ArrangementPlaybackBridge& playbackBridge;

    std::map<juce::String, int> laneIndexForTrack;
    std::map<juce::String, juce::String> clipIdForTrack;

    juce::String lastError;

    int getOrCreateLane(const juce::String& trackId);

    bool refreshPlayback();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        RecordingArrangementIntegration
    )
};
