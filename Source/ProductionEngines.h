#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>
#include <map>

// ============================================================
// STEP 36 — AUDIO ROUTING ENGINE
// ============================================================

class AudioRoutingEngine
{
public:
    static constexpr int maximumTracks = 128;
    static constexpr int maximumBuses = 32;

    struct TrackRoute
    {
        int outputBus = -1; // -1 means master
        bool muted = false;
        float gain = 1.0f;
    };

    AudioRoutingEngine();

    void prepare(int channels, int maximumBlockSize);
    void reset();

    bool setTrackOutput(int track, int bus);
    bool setTrackGain(int track, float gain);
    bool setTrackMuted(int track, bool muted);

    bool setBusGain(int bus, float gain);
    bool setBusMuted(int bus, bool muted);

    void beginBlock();
    void routeTrack(int track, const juce::AudioBuffer<float>& input);
    void addToBus(int bus, const juce::AudioBuffer<float>& input);
    void finishBlock(juce::AudioBuffer<float>& masterOutput);

    TrackRoute getTrackRoute(int track) const;

private:
    struct Bus
    {
        juce::AudioBuffer<float> buffer;
        std::atomic<float> gain { 1.0f };
        std::atomic<bool> muted { false };
    };

    std::vector<TrackRoute> routes;
    std::vector<std::unique_ptr<Bus>> buses;

    int channelCount = 2;
    int blockSize = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioRoutingEngine)
};


// ============================================================
// STEP 37 — AUTOMATION ENGINE
// ============================================================

class AutomationEngine
{
public:
    // Core Integration build fix: the non-copyable macro below
    // declares a deleted copy constructor, which suppresses the
    // implicit default constructor - and nothing had ever
    // constructed an AutomationEngine before the automation
    // driver needed one. Declared explicitly so the engine can
    // be owned (MainComponent, tests).
    AutomationEngine() = default;

    enum class Parameter
    {
        Volume,
        Pan,
        Mute,
        Cutoff,
        Resonance,
        ReverbWet,
        DelayWet,
        PluginParameter
    };

    struct Point
    {
        double timeSeconds = 0.0;
        float value = 0.0f;
    };

    struct Lane
    {
        juce::String id;
        juce::String targetId;
        Parameter parameter = Parameter::Volume;
        std::vector<Point> points;
        bool enabled = true;
    };

    juce::String createLane(
        const juce::String& targetId,
        Parameter parameter);

    bool removeLane(const juce::String& laneId);

    bool addPoint(
        const juce::String& laneId,
        double timeSeconds,
        float value);

    bool movePoint(
        const juce::String& laneId,
        int pointIndex,
        double newTime,
        float newValue);

    bool removePoint(
        const juce::String& laneId,
        int pointIndex);

    bool setLaneEnabled(
        const juce::String& laneId,
        bool enabled);

    float getValueAtTime(
        const juce::String& laneId,
        double timeSeconds,
        float defaultValue = 0.0f) const;

    bool getLane(
        const juce::String& laneId,
        Lane& result) const;

    int getLaneCount() const;

    void clear();

private:
    std::vector<Lane> lanes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutomationEngine)
};


// ============================================================
// STEP 38 — MIDI ROUTING ENGINE
// ============================================================

class MIDIRoutingEngine
{
public:
    struct Route
    {
        int inputChannel = 0;   // 0 means any channel
        int outputChannel = 1;  // MIDI channels are 1–16
        int transposeSemitones = 0;
        int velocityScale = 100;
        bool enabled = true;
    };

    MIDIRoutingEngine();

    bool setRoute(int routeIndex, const Route& route);
    bool removeRoute(int routeIndex);

    void setGlobalTranspose(int semitones);
    int getGlobalTranspose() const;

    void setVelocityScale(float scale);
    float getVelocityScale() const;

    void process(
        const juce::MidiBuffer& input,
        juce::MidiBuffer& output,
        int startSample,
        int numberOfSamples);

    int getRouteCount() const;

private:
    std::map<int, Route> routes;
    std::atomic<int> globalTranspose { 0 };
    std::atomic<float> globalVelocityScale { 1.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MIDIRoutingEngine)
};


// ============================================================
// STEP 39 — ADVANCED PIANO ROLL ENGINE
// ============================================================

class AdvancedPianoRollEngine
{
public:
    struct Note
    {
        juce::String id;
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 1.0;
        int velocity = 100;
        int channel = 1;
        bool selected = false;
    };

    AdvancedPianoRollEngine();

    juce::String addNote(
        int pitch,
        double startBeat,
        double lengthBeats,
        int velocity = 100,
        int channel = 1);

    bool removeNote(const juce::String& noteId);

    bool moveNote(
        const juce::String& noteId,
        double newStartBeat,
        int newPitch);

    bool resizeNote(
        const juce::String& noteId,
        double newLengthBeats);

    bool setVelocity(
        const juce::String& noteId,
        int velocity);

    bool setQuantization(double beatDivision);
    double getQuantization() const;

    void quantizeAllNotes();
    void selectAll(bool selected);

    void createChord(
        int rootPitch,
        const std::vector<int>& intervals,
        double startBeat,
        double lengthBeats,
        int velocity = 100);

    juce::MidiMessageSequence createMidiSequence() const;

    const std::vector<Note>& getNotes() const;
    int getNoteCount() const;
    void clear();

private:
    std::vector<Note> notes;
    double quantization = 0.25;

    double quantizeBeat(double beat) const;
    Note* findNote(const juce::String& noteId);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        AdvancedPianoRollEngine)
};


// ============================================================
// STEP 40 — VIRTUAL INSTRUMENT RACK
// ============================================================

class VirtualInstrumentRack
{
public:
    struct InstrumentInfo
    {
        juce::String id;
        juce::String name;
        juce::String manufacturer;
        bool loaded = false;
        bool enabled = true;
    };

    VirtualInstrumentRack();
    ~VirtualInstrumentRack();

    void initialize(double sampleRate, int blockSize);

    bool loadInstrument(
        const juce::PluginDescription& description,
        juce::String& error);

    void unloadInstrument();

    bool isInstrumentLoaded() const;
    InstrumentInfo getInstrumentInfo() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void processBlock(
        juce::AudioBuffer<float>& audio,
        juce::MidiBuffer& midi);

    juce::AudioPluginFormatManager& getFormatManager();
    juce::KnownPluginList& getKnownPluginList();

private:
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;

    std::unique_ptr<juce::AudioPluginInstance> instrument;

    double sampleRate = 44100.0;
    int maximumBlockSize = 512;

    std::atomic<bool> enabled { true };

    InstrumentInfo instrumentInfo;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        VirtualInstrumentRack)
};
