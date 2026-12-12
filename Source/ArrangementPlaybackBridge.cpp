#include "ArrangementPlaybackBridge.h"

#include <map>

ArrangementPlaybackBridge::ArrangementPlaybackBridge(
    AudioPlaybackEngine& playback,
    TimelineClipArrangement& arrangement)
    : playbackEngine(playback),
      timelineArrangement(arrangement)
{
}

bool ArrangementPlaybackBridge::rebuildPlaybackClips()
{
    lastError.clear();

    // Remove the previous playback snapshot.
    playbackEngine.clearClips();

    const auto clips =
        timelineArrangement.getClipManager().getAllClips();

    // Core Integration: map every clip to the index of the lane
    // that holds it. In the integrated path the lane index IS the
    // ProfessionalMixer channel the clip renders through, so a
    // clip sounds through its own track's volume, pan, mute,
    // solo and insert chain. Clips not found on any lane fall
    // back to channel 0.
    std::map<juce::String, int> laneIndexForClip;

    for (int laneIndex = 0;
         laneIndex < timelineArrangement.getNumLanes();
         ++laneIndex)
    {
        auto* lane = timelineArrangement.getLane(laneIndex);

        if (lane == nullptr)
            continue;

        for (auto* laneClip : lane->getClips())
        {
            if (laneClip != nullptr)
                laneIndexForClip[laneClip->getClipId()] = laneIndex;
        }
    }

    int loadedCount = 0;

    for (auto* clip : clips)
    {
        if (clip == nullptr)
            continue;

        // This playback engine currently handles audio clips.
        if (clip->getClipType() != TimelineClip::ClipType::Audio)
            continue;

        const juce::File sourceFile = clip->getSourceFile();

        if (!sourceFile.existsAsFile())
        {
            lastError =
                "Missing audio file: " + clip->getClipName();

            continue;
        }

        const double duration = clip->getDuration();

        if (duration <= 0.0)
        {
            lastError =
                "Invalid clip duration: " + clip->getClipName();

            continue;
        }

        int trackIndex = 0;

        const auto laneIt = laneIndexForClip.find(clip->getClipId());

        if (laneIt != laneIndexForClip.end())
            trackIndex = laneIt->second;

        const bool added = playbackEngine.addAudioClip(
            sourceFile,
            clip->getStartTime(),
            clip->getSourceOffset(),
            duration,
            clip->getClipGain(),
            trackIndex
        );

        if (added)
        {
            ++loadedCount;
        }
        else
        {
            lastError =
                "Could not load audio clip: " + clip->getClipName();
        }
    }

    return loadedCount > 0 || clips.empty();
}

void ArrangementPlaybackBridge::clearPlaybackClips()
{
    playbackEngine.clearClips();
    lastError.clear();
}

void ArrangementPlaybackBridge::updatePlaybackPosition(
    double seconds)
{
    playbackEngine.setPlaybackPosition(seconds);
}

int ArrangementPlaybackBridge::getLoadedClipCount() const
{
    return playbackEngine.getNumberOfClips();
}

juce::String ArrangementPlaybackBridge::getLastError() const
{
    return lastError;
}
