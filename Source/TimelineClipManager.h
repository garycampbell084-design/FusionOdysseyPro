#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>
#include <functional>

#include "TimelineClip.h"

class TimelineClipManager
{
public:
    TimelineClipManager();
    ~TimelineClipManager();

    // Create clips.
    TimelineClip* addAudioClip(
        const juce::String& name = "Audio Clip"
    );

    TimelineClip* addMidiClip(
        const juce::String& name = "MIDI Clip"
    );

    // Import audio into a new clip.
    TimelineClip* importAudioFile(
        const juce::File& audioFile
    );

    // Remove clips.
    bool removeClip(const juce::String& clipId);
    void removeAllClips();

    // Find clips.
    TimelineClip* getClip(const juce::String& clipId);
    TimelineClip* getClipByIndex(int index);

    int getNumClips() const;

    // Selection.
    void selectClip(const juce::String& clipId);
    void clearSelection();

    TimelineClip* getSelectedClip() const;
    juce::String getSelectedClipId() const;

    // Clip operations.
    bool moveClip(
        const juce::String& clipId,
        double newStartTime
    );

    bool resizeClip(
        const juce::String& clipId,
        double newDuration
    );

    bool setClipMuted(
        const juce::String& clipId,
        bool muted
    );

    bool setClipGain(
        const juce::String& clipId,
        float gain
    );

    bool setClipColour(
        const juce::String& clipId,
        juce::Colour colour
    );

    // Timeline information.
    double getProjectDuration() const;

    std::vector<TimelineClip*> getAllClips() const;

    // Notifications.
    std::function<void(TimelineClip*)> onClipAdded;
    std::function<void(TimelineClip*)> onClipRemoved;
    std::function<void(TimelineClip*)> onClipSelected;
    std::function<void(TimelineClip*)> onClipChanged;

    void clear();

private:

    struct ClipEntry
    {
        juce::String id;
        std::unique_ptr<TimelineClip> clip;
    };

    std::vector<ClipEntry> clips;

    juce::String selectedClipId;

    int nextAudioClipNumber = 1;
    int nextMidiClipNumber = 1;

    TimelineClip* createClip(
        const juce::String& name,
        TimelineClip::ClipType type
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TimelineClipManager
    )
};
