#pragma once

#include <JuceHeader.h>
#include <vector>
#include <atomic>

// ============================================================
// STEP 42 — DRUM SEQUENCER
// ============================================================

class DrumSequencer
{
public:
    static constexpr int maximumDrumTracks = 16;
    static constexpr int maximumSteps = 64;

    struct Step
    {
        bool active = false;
        int velocity = 100;
        double probability = 1.0;
    };

    struct DrumTrack
    {
        juce::String id;
        juce::String name;
        int midiNote = 36;
        int midiChannel = 10;
        bool muted = false;
        std::vector<Step> steps;
    };

    DrumSequencer();

    int addTrack(const juce::String& name, int midiNote);
    bool removeTrack(int trackIndex);

    bool setStep(int trackIndex, int stepIndex,
                 bool active, int velocity = 100);

    bool setStepProbability(
        int trackIndex, int stepIndex, double probability);

    bool setTrackMuted(int trackIndex, bool muted);

    bool setPatternLength(int steps);
    int getPatternLength() const;

    void setSwing(float amount);
    float getSwing() const;

    void setStepsPerBeat(double value);
    void setTempo(double bpm);

    void setSeed(int seed);

    void generateMidi(
        juce::MidiBuffer& output,
        int startSample,
        int numberOfSamples,
        double sampleRate,
        double startBeat);

    const std::vector<DrumTrack>& getTracks() const;
    void clear();

private:
    std::vector<DrumTrack> tracks;

    int patternLength = 16;
    double stepsPerBeat = 4.0;
    double tempo = 120.0;
    float swing = 0.0f;

    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumSequencer)
};


// ============================================================
// STEP 43 — ADVANCED RECORDING / TAKE MANAGEMENT
// ============================================================

class AdvancedRecordingManager
{
public:
    struct Take
    {
        juce::String id;
        juce::String trackId;
        juce::File audioFile;
        double startSeconds = 0.0;
        double durationSeconds = 0.0;
        int takeNumber = 0;
        bool selected = false;
    };

    AdvancedRecordingManager();

    void setPunchIn(double seconds);
    void setPunchOut(double seconds);
    void enablePunchRecording(bool enabled);

    void setLoopRange(double startSeconds, double endSeconds);
    void enableLoopRecording(bool enabled);

    bool isPunchActive(double playheadSeconds) const;
    bool isLoopEnabled() const;

    double getPunchIn() const;
    double getPunchOut() const;
    double getLoopStart() const;
    double getLoopEnd() const;

    juce::String addTake(
        const juce::String& trackId,
        const juce::File& file,
        double startSeconds,
        double durationSeconds);

    bool removeTake(const juce::String& takeId);
    bool selectTake(const juce::String& takeId);

    std::vector<Take> getTakesForTrack(
        const juce::String& trackId) const;

    std::vector<Take> getAllTakes() const;

    void clearTrackTakes(const juce::String& trackId);
    void clearAllTakes();

private:
    std::vector<Take> takes;

    double punchIn = 0.0;
    double punchOut = 0.0;
    double loopStart = 0.0;
    double loopEnd = 0.0;

    bool punchEnabled = false;
    bool loopEnabled = false;

    int nextTakeNumber = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        AdvancedRecordingManager)
};


// ============================================================
// STEP 44 — COMPING ENGINE
// ============================================================

class CompingEngine
{
public:
    struct CompSegment
    {
        juce::String id;
        juce::String takeId;
        juce::File sourceFile;

        double timelineStart = 0.0;
        double timelineEnd = 0.0;

        double sourceStart = 0.0;

        float fadeInSeconds = 0.01f;
        float fadeOutSeconds = 0.01f;

        bool muted = false;
    };

    CompingEngine();

    bool addSegment(
        const juce::String& takeId,
        const juce::File& sourceFile,
        double timelineStart,
        double timelineEnd,
        double sourceStart);

    bool removeSegment(const juce::String& segmentId);

    bool moveSegment(
        const juce::String& segmentId,
        double newStart,
        double newEnd);

    bool setSegmentSource(
        const juce::String& segmentId,
        const juce::String& takeId,
        const juce::File& sourceFile,
        double sourceStart);

    bool setCrossfade(
        const juce::String& segmentId,
        float fadeInSeconds,
        float fadeOutSeconds);

    bool setSegmentMuted(
        const juce::String& segmentId,
        bool muted);

    std::vector<CompSegment> getSegments() const;

    void sortSegments();
    void clear();

private:
    std::vector<CompSegment> segments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CompingEngine)
};


// ============================================================
// STEP 45 — TIME STRETCH AND PITCH ENGINE
// ============================================================

class TimePitchEngine
{
public:
    TimePitchEngine();

    void setSpeedRatio(double ratio);
    double getSpeedRatio() const;

    void setPitchSemitones(double semitones);
    double getPitchSemitones() const;

    void setPreservePitch(bool preserve);
    bool getPreservePitch() const;

    bool processResampled(
        const juce::AudioBuffer<float>& source,
        juce::AudioBuffer<float>& destination,
        double sourceSampleRate,
        double destinationSampleRate,
        double sourceStartSeconds = 0.0);

    double getPlaybackRate() const;

private:
    std::atomic<double> speedRatio { 1.0 };
    std::atomic<double> pitchSemitones { 0.0 };
    std::atomic<bool> preservePitch { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimePitchEngine)
};
