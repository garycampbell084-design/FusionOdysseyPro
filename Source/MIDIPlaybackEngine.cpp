#include "MIDIPlaybackEngine.h"

#include <algorithm>

MIDIPlaybackEngine::MIDIPlaybackEngine()
{
}

MIDIPlaybackEngine::~MIDIPlaybackEngine()
{
    stopPlayback();
}

void MIDIPlaybackEngine::prepare(
    double newSampleRate,
    int maximumBlockSize)
{
    juce::ignoreUnused(maximumBlockSize);

    if (newSampleRate > 0.0)
        sampleRate.store(newSampleRate);
}

void MIDIPlaybackEngine::setTempo(double bpm)
{
    tempo.store(juce::jlimit(1.0, 999.0, bpm));
}

double MIDIPlaybackEngine::getTempo() const
{
    return tempo.load();
}

void MIDIPlaybackEngine::setPositionInBeats(double beats)
{
    const double clamped = juce::jmax(0.0, beats);

    positionInBeats.store(clamped);

    // A seek restarts emission at the new position: events
    // before it are history, not deferred events.
    gatherStartBeat.store(clamped);
}

double MIDIPlaybackEngine::getPositionInBeats() const
{
    return positionInBeats.load();
}

bool MIDIPlaybackEngine::addMIDIClip(
    const juce::MidiMessageSequence& sequence,
    double startBeat,
    double lengthInBeats)
{
    if (startBeat < 0.0 || lengthInBeats <= 0.0)
        return false;

    ClipData clip;

    clip.id = juce::Uuid().toString();
    clip.sequence = sequence;
    clip.startBeat = startBeat;
    clip.lengthInBeats = lengthInBeats;

    const juce::ScopedLock lock(clipLock);

    clips.push_back(std::move(clip));

    return true;
}

bool MIDIPlaybackEngine::removeMIDIClip(
    const juce::String& clipId)
{
    const juce::ScopedLock lock(clipLock);

    auto oldSize = clips.size();

    clips.erase(
        std::remove_if(
            clips.begin(),
            clips.end(),
            [&](const ClipData& clip)
            {
                return clip.id == clipId;
            }
        ),
        clips.end()
    );

    return clips.size() != oldSize;
}

void MIDIPlaybackEngine::clearClips()
{
    const juce::ScopedLock lock(clipLock);

    clips.clear();
}

void MIDIPlaybackEngine::setClipMuted(
    const juce::String& clipId,
    bool muted)
{
    const juce::ScopedLock lock(clipLock);

    for (auto& clip : clips)
    {
        if (clip.id == clipId)
        {
            clip.muted = muted;
            return;
        }
    }
}

void MIDIPlaybackEngine::startPlayback()
{
    playing.store(true);
}

void MIDIPlaybackEngine::stopPlayback()
{
    playing.store(false);
}

bool MIDIPlaybackEngine::isPlaying() const
{
    return playing.load();
}

void MIDIPlaybackEngine::processBlock(
    juce::MidiBuffer& midiBuffer,
    int numberOfSamples)
{
    if (!playing.load() || numberOfSamples <= 0)
        return;

    const double currentTempo = tempo.load();
    const double currentSampleRate = sampleRate.load();

    if (currentTempo <= 0.0 || currentSampleRate <= 0.0)
        return;

    const double samplesPerBeat =
        currentSampleRate * 60.0 / currentTempo;

    const double blockStartBeat =
        positionInBeats.load();

    const double blockLengthBeats =
        static_cast<double>(numberOfSamples) / samplesPerBeat;

    const double blockEndBeat =
        blockStartBeat + blockLengthBeats;

    // Step 56: the position advances by the full block length
    // unconditionally - a contended clip lock must not freeze
    // the transport while audio keeps moving (the old code
    // returned early and the position drifted permanently
    // behind the audio).
    positionInBeats.store(blockEndBeat);

    const juce::ScopedTryLock lock(clipLock);

    if (!lock.isLocked())
    {
        // Deferred, not dropped: gatherStartBeat stays where it
        // is, so the next uncontended block gathers this block's
        // events as well (late ones land at sample position 0).
        return;
    }

    // Gather from the emission cursor, which may be earlier
    // than this block's start if previous blocks were contended.
    const double gatherStart = juce::jmin(
        gatherStartBeat.load(), blockStartBeat);

    for (const auto& clip : clips)
    {
        if (clip.muted)
            continue;

        const double clipStart = clip.startBeat;

        const double clipEnd =
            clipStart + clip.lengthInBeats;

        if (clipEnd <= gatherStart ||
            clipStart >= blockEndBeat)
            continue;

        for (int eventIndex = 0;
             eventIndex < clip.sequence.getNumEvents();
             ++eventIndex)
        {
            const auto* event =
                clip.sequence.getEventPointer(eventIndex);

            if (event == nullptr)
                continue;

            const double eventBeat =
                clipStart +
                event->message.getTimeStamp();

            if (eventBeat < gatherStart ||
                eventBeat >= blockEndBeat ||
                eventBeat < clipStart ||
                eventBeat >= clipEnd)
                continue;

            // Events are emitted in sequence order, so matched
            // note on/off pairs stay matched; a deferred pair
            // clamped to position 0 keeps its relative order.
            const double offsetBeats =
                eventBeat - blockStartBeat;

            const int samplePosition =
                juce::jlimit(
                    0,
                    numberOfSamples - 1,
                    static_cast<int>(
                        std::round(
                            offsetBeats * samplesPerBeat
                        )
                    )
                );

            midiBuffer.addEvent(
                event->message,
                samplePosition
            );
        }
    }

    gatherStartBeat.store(blockEndBeat);
}

int MIDIPlaybackEngine::getNumberOfClips() const
{
    const juce::ScopedLock lock(clipLock);

    return static_cast<int>(clips.size());
}
