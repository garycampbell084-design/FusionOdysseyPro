#include "TimelineClipManager.h"

TimelineClipManager::TimelineClipManager() = default;

TimelineClipManager::~TimelineClipManager()
{
    clear();
}

// Create a clip.

TimelineClip* TimelineClipManager::createClip(
    const juce::String& name,
    TimelineClip::ClipType type
)
{
    ClipEntry entry;

    entry.clip = std::make_unique<TimelineClip>(
        name,
        type
    );

    entry.id = entry.clip->getClipId();

    TimelineClip* result = entry.clip.get();

    // Connect clip selection.
    result->onSelected = [this](TimelineClip* selectedClip)
    {
        if (selectedClip != nullptr)
            selectClip(selectedClip->getClipId());
    };

    clips.push_back(std::move(entry));

    if (onClipAdded)
        onClipAdded(result);

    return result;
}

// Add audio clip.

TimelineClip* TimelineClipManager::addAudioClip(
    const juce::String& name
)
{
    juce::String clipName = name;

    if (name == "Audio Clip")
    {
        clipName += " " +
            juce::String(nextAudioClipNumber++);
    }

    return createClip(
        clipName,
        TimelineClip::ClipType::Audio
    );
}

// Add MIDI clip.

TimelineClip* TimelineClipManager::addMidiClip(
    const juce::String& name
)
{
    juce::String clipName = name;

    if (name == "MIDI Clip")
    {
        clipName += " " +
            juce::String(nextMidiClipNumber++);
    }

    return createClip(
        clipName,
        TimelineClip::ClipType::MIDI
    );
}

// Import an audio file.

TimelineClip* TimelineClipManager::importAudioFile(
    const juce::File& audioFile
)
{
    if (!audioFile.existsAsFile())
        return nullptr;

    auto* clip = createClip(
        audioFile.getFileNameWithoutExtension(),
        TimelineClip::ClipType::Audio
    );

    if (clip == nullptr)
        return nullptr;

    if (!clip->loadAudioFile(audioFile))
    {
        removeClip(clip->getClipId());
        return nullptr;
    }

    if (onClipChanged)
        onClipChanged(clip);

    return clip;
}

// Remove one clip.

bool TimelineClipManager::removeClip(
    const juce::String& clipId
)
{
    for (auto iterator = clips.begin();
         iterator != clips.end();
         ++iterator)
    {
        if (iterator->id == clipId)
        {
            TimelineClip* removedClip = iterator->clip.get();

            if (onClipRemoved)
                onClipRemoved(removedClip);

            if (selectedClipId == clipId)
                selectedClipId.clear();

            clips.erase(iterator);

            return true;
        }
    }

    return false;
}

// Remove every clip.

void TimelineClipManager::removeAllClips()
{
    if (onClipRemoved)
    {
        for (auto& entry : clips)
        {
            if (entry.clip)
                onClipRemoved(entry.clip.get());
        }
    }

    clips.clear();
    selectedClipId.clear();
}

// Find clip by ID.

TimelineClip* TimelineClipManager::getClip(
    const juce::String& clipId
)
{
    for (auto& entry : clips)
    {
        if (entry.id == clipId)
            return entry.clip.get();
    }

    return nullptr;
}

// Find clip by index.

TimelineClip* TimelineClipManager::getClipByIndex(int index)
{
    if (index < 0 || index >= static_cast<int>(clips.size()))
        return nullptr;

    return clips[static_cast<size_t>(index)].clip.get();
}

// Number of clips.

int TimelineClipManager::getNumClips() const
{
    return static_cast<int>(clips.size());
}

// Selection.

void TimelineClipManager::selectClip(
    const juce::String& clipId
)
{
    TimelineClip* selected = getClip(clipId);

    if (selected == nullptr)
        return;

    for (auto& entry : clips)
    {
        const bool shouldSelect =
            entry.id == clipId;

        entry.clip->setSelected(shouldSelect);
    }

    selectedClipId = clipId;

    if (onClipSelected)
        onClipSelected(selected);
}

void TimelineClipManager::clearSelection()
{
    for (auto& entry : clips)
        entry.clip->setSelected(false);

    selectedClipId.clear();
}

TimelineClip* TimelineClipManager::getSelectedClip() const
{
    for (const auto& entry : clips)
    {
        if (entry.id == selectedClipId)
            return entry.clip.get();
    }

    return nullptr;
}

juce::String TimelineClipManager::getSelectedClipId() const
{
    return selectedClipId;
}

// Move clip.

bool TimelineClipManager::moveClip(
    const juce::String& clipId,
    double newStartTime
)
{
    auto* clip = getClip(clipId);

    if (clip == nullptr)
        return false;

    clip->setStartTime(
        juce::jmax(0.0, newStartTime)
    );

    if (onClipChanged)
        onClipChanged(clip);

    return true;
}

// Resize clip.

bool TimelineClipManager::resizeClip(
    const juce::String& clipId,
    double newDuration
)
{
    auto* clip = getClip(clipId);

    if (clip == nullptr)
        return false;

    clip->setDuration(
        juce::jmax(0.001, newDuration)
    );

    if (onClipChanged)
        onClipChanged(clip);

    return true;
}

// Mute.

bool TimelineClipManager::setClipMuted(
    const juce::String& clipId,
    bool muted
)
{
    auto* clip = getClip(clipId);

    if (clip == nullptr)
        return false;

    clip->setMuted(muted);

    if (onClipChanged)
        onClipChanged(clip);

    return true;
}

// Gain.

bool TimelineClipManager::setClipGain(
    const juce::String& clipId,
    float gain
)
{
    auto* clip = getClip(clipId);

    if (clip == nullptr)
        return false;

    clip->setClipGain(gain);

    if (onClipChanged)
        onClipChanged(clip);

    return true;
}

// Color.

bool TimelineClipManager::setClipColour(
    const juce::String& clipId,
    juce::Colour colour
)
{
    auto* clip = getClip(clipId);

    if (clip == nullptr)
        return false;

    clip->setClipColour(colour);

    if (onClipChanged)
        onClipChanged(clip);

    return true;
}

// Calculate project duration.

double TimelineClipManager::getProjectDuration() const
{
    double projectDuration = 0.0;

    for (const auto& entry : clips)
    {
        if (!entry.clip)
            continue;

        const double clipEnd =
            entry.clip->getStartTime() +
            entry.clip->getDuration();

        projectDuration = juce::jmax(
            projectDuration,
            clipEnd
        );
    }

    return projectDuration;
}

// Return all clips.

std::vector<TimelineClip*>
TimelineClipManager::getAllClips() const
{
    std::vector<TimelineClip*> result;

    result.reserve(clips.size());

    for (const auto& entry : clips)
    {
        if (entry.clip)
            result.push_back(entry.clip.get());
    }

    return result;
}

// Clear manager.

void TimelineClipManager::clear()
{
    removeAllClips();

    nextAudioClipNumber = 1;
    nextMidiClipNumber = 1;
}
