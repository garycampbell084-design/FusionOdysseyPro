#include "AdvancedProduction.h"
#include <algorithm>
#include <cmath>

// ============================================================
// STEP 42 — DRUM SEQUENCER
// ============================================================

DrumSequencer::DrumSequencer() = default;

int DrumSequencer::addTrack(
    const juce::String& name,
    int midiNote)
{
    if (tracks.size() >= maximumDrumTracks ||
        midiNote < 0 || midiNote > 127)
        return -1;

    DrumTrack track;
    track.id = juce::Uuid().toString();
    track.name = name;
    track.midiNote = midiNote;
    track.steps.resize(maximumSteps);

    tracks.push_back(std::move(track));

    return static_cast<int>(tracks.size() - 1);
}

bool DrumSequencer::removeTrack(int trackIndex)
{
    if (trackIndex < 0 ||
        trackIndex >= static_cast<int>(tracks.size()))
        return false;

    tracks.erase(tracks.begin() + trackIndex);
    return true;
}

bool DrumSequencer::setStep(
    int trackIndex,
    int stepIndex,
    bool active,
    int velocity)
{
    if (trackIndex < 0 ||
        trackIndex >= static_cast<int>(tracks.size()) ||
        stepIndex < 0 || stepIndex >= maximumSteps)
        return false;

    auto& step = tracks[trackIndex].steps[stepIndex];

    step.active = active;
    step.velocity = juce::jlimit(1, 127, velocity);

    return true;
}

bool DrumSequencer::setStepProbability(
    int trackIndex,
    int stepIndex,
    double probability)
{
    if (trackIndex < 0 ||
        trackIndex >= static_cast<int>(tracks.size()) ||
        stepIndex < 0 || stepIndex >= maximumSteps)
        return false;

    tracks[trackIndex].steps[stepIndex].probability =
        juce::jlimit(0.0, 1.0, probability);

    return true;
}

bool DrumSequencer::setTrackMuted(
    int trackIndex,
    bool muted)
{
    if (trackIndex < 0 ||
        trackIndex >= static_cast<int>(tracks.size()))
        return false;

    tracks[trackIndex].muted = muted;
    return true;
}

bool DrumSequencer::setPatternLength(int steps)
{
    if (steps < 1 || steps > maximumSteps)
        return false;

    patternLength = steps;
    return true;
}

int DrumSequencer::getPatternLength() const
{
    return patternLength;
}

void DrumSequencer::setSwing(float amount)
{
    swing = juce::jlimit(0.0f, 0.99f, amount);
}

float DrumSequencer::getSwing() const
{
    return swing;
}

void DrumSequencer::setStepsPerBeat(double value)
{
    if (value > 0.0 && value <= 16.0)
        stepsPerBeat = value;
}

void DrumSequencer::setTempo(double bpm)
{
    if (bpm >= 20.0 && bpm <= 400.0)
        tempo = bpm;
}

void DrumSequencer::setSeed(int seed)
{
    random.setSeed(seed);
}

void DrumSequencer::generateMidi(
    juce::MidiBuffer& output,
    int startSample,
    int numberOfSamples,
    double sampleRate,
    double startBeat)
{
    if (sampleRate <= 0.0 ||
        numberOfSamples <= 0 ||
        tempo <= 0.0 ||
        patternLength <= 0)
        return;

    const double endBeat =
        startBeat +
        (static_cast<double>(numberOfSamples) /
         sampleRate) * (tempo / 60.0);

    const int firstStep = static_cast<int>(
        std::floor(startBeat * stepsPerBeat)) - 2;

    const int lastStep = static_cast<int>(
        std::ceil(endBeat * stepsPerBeat)) + 2;

    for (int absoluteStep = firstStep;
         absoluteStep <= lastStep;
         ++absoluteStep)
    {
        if (absoluteStep < 0)
            continue;

        const int patternStep =
            absoluteStep % patternLength;

        double eventBeat =
            static_cast<double>(absoluteStep) / stepsPerBeat;

        // Delay alternate steps to create swing.
        if (absoluteStep % 2 != 0)
        {
            eventBeat +=
                (swing * 0.5) / stepsPerBeat;
        }

        if (eventBeat < startBeat || eventBeat >= endBeat)
            continue;

        const int samplePosition =
            startSample + static_cast<int>(
                std::round(
                    (eventBeat - startBeat) *
                    (60.0 / tempo) * sampleRate));

        if (samplePosition < startSample ||
            samplePosition >= startSample + numberOfSamples)
            continue;

        for (const auto& track : tracks)
        {
            if (track.muted ||
                patternStep >= static_cast<int>(track.steps.size()))
                continue;

            const auto& step = track.steps[patternStep];

            if (!step.active)
                continue;

            if (step.probability < 1.0 &&
                random.nextDouble() > step.probability)
                continue;

            output.addEvent(
                juce::MidiMessage::noteOn(
                    track.midiChannel,
                    track.midiNote,
                    static_cast<juce::uint8>(step.velocity)),
                samplePosition);

            const int noteLength = juce::jmax(
                1, static_cast<int>(sampleRate * 0.08));

            output.addEvent(
                juce::MidiMessage::noteOff(
                    track.midiChannel,
                    track.midiNote),
                samplePosition + noteLength);
        }
    }
}

const std::vector<DrumSequencer::DrumTrack>&
DrumSequencer::getTracks() const
{
    return tracks;
}

void DrumSequencer::clear()
{
    tracks.clear();
}


// ============================================================
// STEP 43 — ADVANCED RECORDING / TAKE MANAGEMENT
// ============================================================

AdvancedRecordingManager::AdvancedRecordingManager() = default;

void AdvancedRecordingManager::setPunchIn(double seconds)
{
    punchIn = juce::jmax(0.0, seconds);
}

void AdvancedRecordingManager::setPunchOut(double seconds)
{
    punchOut = juce::jmax(0.0, seconds);
}

void AdvancedRecordingManager::enablePunchRecording(bool enabled)
{
    punchEnabled = enabled;
}

void AdvancedRecordingManager::setLoopRange(
    double startSeconds,
    double endSeconds)
{
    if (startSeconds < 0.0 || endSeconds <= startSeconds)
        return;

    loopStart = startSeconds;
    loopEnd = endSeconds;
}

void AdvancedRecordingManager::enableLoopRecording(bool enabled)
{
    loopEnabled = enabled;
}

bool AdvancedRecordingManager::isPunchActive(
    double playheadSeconds) const
{
    if (!punchEnabled)
        return true;

    if (punchOut <= punchIn)
        return false;

    return playheadSeconds >= punchIn &&
           playheadSeconds < punchOut;
}

bool AdvancedRecordingManager::isLoopEnabled() const
{
    return loopEnabled && loopEnd > loopStart;
}

double AdvancedRecordingManager::getPunchIn() const
{
    return punchIn;
}

double AdvancedRecordingManager::getPunchOut() const
{
    return punchOut;
}

double AdvancedRecordingManager::getLoopStart() const
{
    return loopStart;
}

double AdvancedRecordingManager::getLoopEnd() const
{
    return loopEnd;
}

juce::String AdvancedRecordingManager::addTake(
    const juce::String& trackId,
    const juce::File& file,
    double startSeconds,
    double durationSeconds)
{
    if (trackId.isEmpty() ||
        !file.existsAsFile() ||
        startSeconds < 0.0 ||
        durationSeconds <= 0.0)
        return {};

    Take take;
    take.id = juce::Uuid().toString();
    take.trackId = trackId;
    take.audioFile = file;
    take.startSeconds = startSeconds;
    take.durationSeconds = durationSeconds;
    take.takeNumber = nextTakeNumber++;

    takes.push_back(take);

    return take.id;
}

bool AdvancedRecordingManager::removeTake(
    const juce::String& takeId)
{
    auto it = std::find_if(
        takes.begin(), takes.end(),
        [&](const Take& take)
        {
            return take.id == takeId;
        });

    if (it == takes.end())
        return false;

    takes.erase(it);
    return true;
}

bool AdvancedRecordingManager::selectTake(
    const juce::String& takeId)
{
    bool found = false;

    for (auto& take : takes)
    {
        if (take.id == takeId)
        {
            take.selected = true;
            found = true;
        }
        else if (take.trackId ==
                 [&]() -> juce::String
                 {
                     for (const auto& item : takes)
                         if (item.id == takeId)
                             return item.trackId;
                     return {};
                 }())
        {
            take.selected = false;
        }
    }

    return found;
}

std::vector<AdvancedRecordingManager::Take>
AdvancedRecordingManager::getTakesForTrack(
    const juce::String& trackId) const
{
    std::vector<Take> result;

    for (const auto& take : takes)
        if (take.trackId == trackId)
            result.push_back(take);

    return result;
}

std::vector<AdvancedRecordingManager::Take>
AdvancedRecordingManager::getAllTakes() const
{
    return takes;
}

void AdvancedRecordingManager::clearTrackTakes(
    const juce::String& trackId)
{
    takes.erase(
        std::remove_if(
            takes.begin(), takes.end(),
            [&](const Take& take)
            {
                return take.trackId == trackId;
            }),
        takes.end());
}

void AdvancedRecordingManager::clearAllTakes()
{
    takes.clear();
}


// ============================================================
// STEP 44 — COMPING ENGINE
// ============================================================

CompingEngine::CompingEngine() = default;

bool CompingEngine::addSegment(
    const juce::String& takeId,
    const juce::File& sourceFile,
    double timelineStart,
    double timelineEnd,
    double sourceStart)
{
    if (takeId.isEmpty() ||
        !sourceFile.existsAsFile() ||
        timelineStart < 0.0 ||
        timelineEnd <= timelineStart ||
        sourceStart < 0.0)
        return false;

    CompSegment segment;
    segment.id = juce::Uuid().toString();
    segment.takeId = takeId;
    segment.sourceFile = sourceFile;
    segment.timelineStart = timelineStart;
    segment.timelineEnd = timelineEnd;
    segment.sourceStart = sourceStart;

    segments.push_back(segment);
    sortSegments();

    return true;
}

bool CompingEngine::removeSegment(
    const juce::String& segmentId)
{
    auto it = std::find_if(
        segments.begin(), segments.end(),
        [&](const CompSegment& segment)
        {
            return segment.id == segmentId;
        });

    if (it == segments.end())
        return false;

    segments.erase(it);
    return true;
}

bool CompingEngine::moveSegment(
    const juce::String& segmentId,
    double newStart,
    double newEnd)
{
    if (newStart < 0.0 || newEnd <= newStart)
        return false;

    for (auto& segment : segments)
    {
        if (segment.id == segmentId)
        {
            segment.timelineStart = newStart;
            segment.timelineEnd = newEnd;
            sortSegments();
            return true;
        }
    }

    return false;
}

bool CompingEngine::setSegmentSource(
    const juce::String& segmentId,
    const juce::String& takeId,
    const juce::File& sourceFile,
    double sourceStart)
{
    if (takeId.isEmpty() ||
        !sourceFile.existsAsFile() ||
        sourceStart < 0.0)
        return false;

    for (auto& segment : segments)
    {
        if (segment.id == segmentId)
        {
            segment.takeId = takeId;
            segment.sourceFile = sourceFile;
            segment.sourceStart = sourceStart;
            return true;
        }
    }

    return false;
}

bool CompingEngine::setCrossfade(
    const juce::String& segmentId,
    float fadeInSeconds,
    float fadeOutSeconds)
{
    if (fadeInSeconds < 0.0f || fadeOutSeconds < 0.0f)
        return false;

    for (auto& segment : segments)
    {
        if (segment.id == segmentId)
        {
            const float duration = static_cast<float>(
                segment.timelineEnd - segment.timelineStart);

            segment.fadeInSeconds =
                juce::jmin(fadeInSeconds, duration);

            segment.fadeOutSeconds =
                juce::jmin(fadeOutSeconds, duration);

            return true;
        }
    }

    return false;
}

bool CompingEngine::setSegmentMuted(
    const juce::String& segmentId,
    bool muted)
{
    for (auto& segment : segments)
    {
        if (segment.id == segmentId)
        {
            segment.muted = muted;
            return true;
        }
    }

    return false;
}

std::vector<CompingEngine::CompSegment>
CompingEngine::getSegments() const
{
    return segments;
}

void CompingEngine::sortSegments()
{
    std::sort(
        segments.begin(), segments.end(),
        [](const CompSegment& a, const CompSegment& b)
        {
            return a.timelineStart < b.timelineStart;
        });
}

void CompingEngine::clear()
{
    segments.clear();
}


// ============================================================
// STEP 45 — TIME STRETCH AND PITCH ENGINE
// ============================================================

TimePitchEngine::TimePitchEngine() = default;

void TimePitchEngine::setSpeedRatio(double ratio)
{
    speedRatio.store(juce::jlimit(0.25, 4.0, ratio));
}

double TimePitchEngine::getSpeedRatio() const
{
    return speedRatio.load();
}

void TimePitchEngine::setPitchSemitones(double semitones)
{
    pitchSemitones.store(
        juce::jlimit(-24.0, 24.0, semitones));
}

double TimePitchEngine::getPitchSemitones() const
{
    return pitchSemitones.load();
}

void TimePitchEngine::setPreservePitch(bool preserve)
{
    preservePitch.store(preserve);
}

bool TimePitchEngine::getPreservePitch() const
{
    return preservePitch.load();
}

double TimePitchEngine::getPlaybackRate() const
{
    const double pitchRatio = std::pow(
        2.0, pitchSemitones.load() / 12.0);

    return speedRatio.load() * pitchRatio;
}

bool TimePitchEngine::processResampled(
    const juce::AudioBuffer<float>& source,
    juce::AudioBuffer<float>& destination,
    double sourceSampleRate,
    double destinationSampleRate,
    double sourceStartSeconds)
{
    if (source.getNumSamples() <= 0 ||
        source.getNumChannels() <= 0 ||
        destination.getNumSamples() <= 0 ||
        destination.getNumChannels() <= 0 ||
        sourceSampleRate <= 0.0 ||
        destinationSampleRate <= 0.0 ||
        sourceStartSeconds < 0.0)
        return false;

    // This basic resampler changes speed and pitch together.
    // Independent pitch preservation requires a time-stretch
    // algorithm such as a phase vocoder or a licensed library.
    if (preservePitch.load())
        return false;

    const double playbackRate = getPlaybackRate();

    if (playbackRate <= 0.0)
        return false;

    const double sourceStart =
        sourceStartSeconds * sourceSampleRate;

    const int sourceChannels = source.getNumChannels();
    const int destinationChannels =
        destination.getNumChannels();

    const int sourceLength = source.getNumSamples();
    const int destinationLength =
        destination.getNumSamples();

    for (int channel = 0;
         channel < destinationChannels;
         ++channel)
    {
        const int sourceChannel =
            juce::jmin(channel, sourceChannels - 1);

        float* output = destination.getWritePointer(channel);

        for (int i = 0; i < destinationLength; ++i)
        {
            const double sourcePosition =
                sourceStart +
                (static_cast<double>(i) *
                 sourceSampleRate / destinationSampleRate *
                 playbackRate);

            const int index =
                static_cast<int>(sourcePosition);

            if (index < 0 || index >= sourceLength)
            {
                output[i] = 0.0f;
                continue;
            }

            const int nextIndex =
                juce::jmin(index + 1, sourceLength - 1);

            const float fraction =
                static_cast<float>(sourcePosition - index);

            const float first =
                source.getSample(sourceChannel, index);

            const float second =
                source.getSample(sourceChannel, nextIndex);

            output[i] = first + (second - first) * fraction;
        }
    }

    return true;
}
