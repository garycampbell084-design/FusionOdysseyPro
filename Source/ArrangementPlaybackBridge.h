#pragma once

#include <JuceHeader.h>

#include "AudioPlaybackEngine.h"
#include "TimelineClipArrangement.h"

class ArrangementPlaybackBridge
{
public:
    ArrangementPlaybackBridge(
        AudioPlaybackEngine& playback,
        TimelineClipArrangement& arrangement
    );

    bool rebuildPlaybackClips();

    void clearPlaybackClips();

    void updatePlaybackPosition(double seconds);

    int getLoadedClipCount() const;

    juce::String getLastError() const;

private:
    AudioPlaybackEngine& playbackEngine;
    TimelineClipArrangement& timelineArrangement;

    juce::String lastError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ArrangementPlaybackBridge
    )
};
