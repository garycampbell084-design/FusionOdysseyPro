#include "ProductionEngines.h"
#include <algorithm>
#include <cmath>

// ============================================================
// STEP 36 — AUDIO ROUTING ENGINE
// ============================================================

AudioRoutingEngine::AudioRoutingEngine()
{
    routes.resize(maximumTracks);

    for (int i = 0; i < maximumBuses; ++i)
        buses.push_back(std::make_unique<Bus>());
}

void AudioRoutingEngine::prepare(int channels, int maximumBlockSize)
{
    channelCount = juce::jlimit(1, 2, channels);
    blockSize = juce::jmax(1, maximumBlockSize);

    for (auto& bus : buses)
        bus->buffer.setSize(channelCount, blockSize);
}

void AudioRoutingEngine::reset()
{
    for (auto& bus : buses)
        bus->buffer.clear();
}

bool AudioRoutingEngine::setTrackOutput(int track, int bus)
{
    if (track < 0 || track >= maximumTracks ||
        bus < -1 || bus >= maximumBuses)
        return false;

    routes[track].outputBus = bus;
    return true;
}

bool AudioRoutingEngine::setTrackGain(int track, float gain)
{
    if (track < 0 || track >= maximumTracks)
        return false;

    routes[track].gain = juce::jlimit(0.0f, 4.0f, gain);
    return true;
}

bool AudioRoutingEngine::setTrackMuted(int track, bool muted)
{
    if (track < 0 || track >= maximumTracks)
        return false;

    routes[track].muted = muted;
    return true;
}

bool AudioRoutingEngine::setBusGain(int bus, float gain)
{
    if (bus < 0 || bus >= maximumBuses)
        return false;

    buses[bus]->gain.store(juce::jlimit(0.0f, 4.0f, gain));
    return true;
}

bool AudioRoutingEngine::setBusMuted(int bus, bool muted)
{
    if (bus < 0 || bus >= maximumBuses)
        return false;

    buses[bus]->muted.store(muted);
    return true;
}

void AudioRoutingEngine::beginBlock()
{
    for (auto& bus : buses)
        bus->buffer.clear();
}

void AudioRoutingEngine::routeTrack(
    int track,
    const juce::AudioBuffer<float>& input)
{
    if (track < 0 || track >= maximumTracks)
        return;

    const auto& route = routes[track];

    if (route.muted)
        return;

    const int samples = juce::jmin(
        input.getNumSamples(), blockSize);

    const int channels = juce::jmin(
        input.getNumChannels(), channelCount);

    if (route.outputBus == -1)
        return; // Master routing is handled by the caller.

    auto& destination = buses[route.outputBus]->buffer;

    for (int ch = 0; ch < channels; ++ch)
        destination.addFrom(
            ch, 0, input, ch, 0, samples, route.gain);
}

void AudioRoutingEngine::addToBus(
    int bus,
    const juce::AudioBuffer<float>& input)
{
    if (bus < 0 || bus >= maximumBuses)
        return;

    auto& destination = buses[bus]->buffer;

    const int channels = juce::jmin(
        destination.getNumChannels(),
        input.getNumChannels());

    const int samples = juce::jmin(
        destination.getNumSamples(),
        input.getNumSamples());

    for (int ch = 0; ch < channels; ++ch)
        destination.addFrom(ch, 0, input, ch, 0, samples);
}

void AudioRoutingEngine::finishBlock(
    juce::AudioBuffer<float>& masterOutput)
{
    masterOutput.clear();

    const int channels = juce::jmin(
        masterOutput.getNumChannels(), channelCount);

    const int samples = juce::jmin(
        masterOutput.getNumSamples(), blockSize);

    for (const auto& bus : buses)
    {
        if (bus->muted.load())
            continue;

        const float gain = bus->gain.load();

        for (int ch = 0; ch < channels; ++ch)
            masterOutput.addFrom(
                ch, 0, bus->buffer, ch, 0, samples, gain);
    }
}

AudioRoutingEngine::TrackRoute
AudioRoutingEngine::getTrackRoute(int track) const
{
    if (track < 0 || track >= maximumTracks)
        return {};

    return routes[track];
}


// ============================================================
// STEP 37 — AUTOMATION ENGINE
// ============================================================

juce::String AutomationEngine::createLane(
    const juce::String& targetId,
    Parameter parameter)
{
    Lane lane;
    lane.id = juce::Uuid().toString();
    lane.targetId = targetId;
    lane.parameter = parameter;

    lanes.push_back(lane);
    return lane.id;
}

bool AutomationEngine::removeLane(const juce::String& laneId)
{
    auto it = std::find_if(
        lanes.begin(), lanes.end(),
        [&](const Lane& lane)
        {
            return lane.id == laneId;
        });

    if (it == lanes.end())
        return false;

    lanes.erase(it);
    return true;
}

bool AutomationEngine::addPoint(
    const juce::String& laneId,
    double timeSeconds,
    float value)
{
    if (timeSeconds < 0.0)
        return false;

    auto it = std::find_if(
        lanes.begin(), lanes.end(),
        [&](const Lane& lane)
        {
            return lane.id == laneId;
        });

    if (it == lanes.end())
        return false;

    it->points.push_back({ timeSeconds, value });

    std::sort(
        it->points.begin(),
        it->points.end(),
        [](const Point& a, const Point& b)
        {
            return a.timeSeconds < b.timeSeconds;
        });

    return true;
}

bool AutomationEngine::movePoint(
    const juce::String& laneId,
    int pointIndex,
    double newTime,
    float newValue)
{
    if (newTime < 0.0)
        return false;

    auto it = std::find_if(
        lanes.begin(), lanes.end(),
        [&](const Lane& lane)
        {
            return lane.id == laneId;
        });

    if (it == lanes.end() ||
        pointIndex < 0 ||
        pointIndex >= static_cast<int>(it->points.size()))
        return false;

    it->points[pointIndex] = { newTime, newValue };

    std::sort(
        it->points.begin(),
        it->points.end(),
        [](const Point& a, const Point& b)
        {
            return a.timeSeconds < b.timeSeconds;
        });

    return true;
}

bool AutomationEngine::removePoint(
    const juce::String& laneId,
    int pointIndex)
{
    auto it = std::find_if(
        lanes.begin(), lanes.end(),
        [&](const Lane& lane)
        {
            return lane.id == laneId;
        });

    if (it == lanes.end() ||
        pointIndex < 0 ||
        pointIndex >= static_cast<int>(it->points.size()))
        return false;

    it->points.erase(it->points.begin() + pointIndex);
    return true;
}

bool AutomationEngine::setLaneEnabled(
    const juce::String& laneId,
    bool shouldEnable)
{
    for (auto& lane : lanes)
    {
        if (lane.id == laneId)
        {
            lane.enabled = shouldEnable;
            return true;
        }
    }

    return false;
}

float AutomationEngine::getValueAtTime(
    const juce::String& laneId,
    double timeSeconds,
    float defaultValue) const
{
    for (const auto& lane : lanes)
    {
        if (lane.id != laneId || !lane.enabled ||
            lane.points.empty())
            continue;

        const auto& points = lane.points;

        if (timeSeconds <= points.front().timeSeconds)
            return points.front().value;

        if (timeSeconds >= points.back().timeSeconds)
            return points.back().value;

        for (size_t i = 1; i < points.size(); ++i)
        {
            const auto& left = points[i - 1];
            const auto& right = points[i];

            if (timeSeconds <= right.timeSeconds)
            {
                const double duration =
                    right.timeSeconds - left.timeSeconds;

                if (duration <= 0.0)
                    return right.value;

                const float proportion =
                    static_cast<float>(
                        (timeSeconds - left.timeSeconds) /
                        duration);

                return left.value +
                    (right.value - left.value) * proportion;
            }
        }
    }

    return defaultValue;
}

bool AutomationEngine::getLane(
    const juce::String& laneId,
    Lane& result) const
{
    for (const auto& lane : lanes)
    {
        if (lane.id == laneId)
        {
            result = lane;
            return true;
        }
    }

    return false;
}

int AutomationEngine::getLaneCount() const
{
    return static_cast<int>(lanes.size());
}

void AutomationEngine::clear()
{
    lanes.clear();
}


// ============================================================
// STEP 38 — MIDI ROUTING ENGINE
// ============================================================

MIDIRoutingEngine::MIDIRoutingEngine() = default;

bool MIDIRoutingEngine::setRoute(
    int routeIndex,
    const Route& route)
{
    if (routeIndex < 0 ||
        route.inputChannel < 0 ||
        route.inputChannel > 16 ||
        route.outputChannel < 1 ||
        route.outputChannel > 16 ||
        route.velocityScale < 0 ||
        route.velocityScale > 200 ||
        route.transposeSemitones < -48 ||
        route.transposeSemitones > 48)
        return false;

    routes[routeIndex] = route;
    return true;
}

bool MIDIRoutingEngine::removeRoute(int routeIndex)
{
    return routes.erase(routeIndex) > 0;
}

void MIDIRoutingEngine::setGlobalTranspose(int semitones)
{
    globalTranspose.store(juce::jlimit(-48, 48, semitones));
}

int MIDIRoutingEngine::getGlobalTranspose() const
{
    return globalTranspose.load();
}

void MIDIRoutingEngine::setVelocityScale(float scale)
{
    globalVelocityScale.store(juce::jlimit(0.0f, 2.0f, scale));
}

float MIDIRoutingEngine::getVelocityScale() const
{
    return globalVelocityScale.load();
}

void MIDIRoutingEngine::process(
    const juce::MidiBuffer& input,
    juce::MidiBuffer& output,
    int startSample,
    int numberOfSamples)
{
    output.clear();

    const int endSample = startSample + numberOfSamples;

    for (const auto metadata : input)
    {
        const int samplePosition = metadata.samplePosition;

        if (samplePosition < startSample ||
            samplePosition >= endSample)
            continue;

        const auto message = metadata.getMessage();

        for (const auto& entry : routes)
        {
            const Route& route = entry.second;

            if (!route.enabled)
                continue;

            if (route.inputChannel != 0 &&
                message.getChannel() != route.inputChannel)
                continue;

            auto transformed = message;

            if (transformed.isNoteOnOrOff())
            {
                if (transformed.isNoteOn())
                {
                    const int pitch = juce::jlimit(
                        0, 127,
                        transformed.getNoteNumber() +
                        route.transposeSemitones +
                        globalTranspose.load());

                    const float velocity =
                        transformed.getFloatVelocity() *
                        (static_cast<float>(route.velocityScale) / 100.0f) *
                        globalVelocityScale.load();

                    transformed = juce::MidiMessage::noteOn(
                        route.outputChannel,
                        pitch,
                        static_cast<juce::uint8>(
                            juce::jlimit(1, 127,
                                static_cast<int>(velocity * 127.0f))));
                }
                else
                {
                    const int pitch = juce::jlimit(
                        0, 127,
                        transformed.getNoteNumber() +
                        route.transposeSemitones +
                        globalTranspose.load());

                    transformed = juce::MidiMessage::noteOff(
                        route.outputChannel, pitch);
                }
            }
            else
            {
                transformed.setChannel(route.outputChannel);
            }

            output.addEvent(transformed, samplePosition);
        }
    }
}

int MIDIRoutingEngine::getRouteCount() const
{
    return static_cast<int>(routes.size());
}


// ============================================================
// STEP 39 — ADVANCED PIANO ROLL ENGINE
// ============================================================

AdvancedPianoRollEngine::AdvancedPianoRollEngine() = default;

juce::String AdvancedPianoRollEngine::addNote(
    int pitch,
    double startBeat,
    double lengthBeats,
    int velocity,
    int channel)
{
    if (pitch < 0 || pitch > 127 ||
        startBeat < 0.0 ||
        lengthBeats <= 0.0 ||
        channel < 1 || channel > 16)
        return {};

    Note note;
    note.id = juce::Uuid().toString();
    note.pitch = pitch;
    note.startBeat = quantizeBeat(startBeat);
    note.lengthBeats = juce::jmax(
        quantization, lengthBeats);
    note.velocity = juce::jlimit(1, 127, velocity);
    note.channel = channel;

    notes.push_back(note);
    return note.id;
}

AdvancedPianoRollEngine::Note*
AdvancedPianoRollEngine::findNote(const juce::String& noteId)
{
    for (auto& note : notes)
    {
        if (note.id == noteId)
            return &note;
    }

    return nullptr;
}

bool AdvancedPianoRollEngine::removeNote(
    const juce::String& noteId)
{
    auto it = std::find_if(
        notes.begin(), notes.end(),
        [&](const Note& note)
        {
            return note.id == noteId;
        });

    if (it == notes.end())
        return false;

    notes.erase(it);
    return true;
}

bool AdvancedPianoRollEngine::moveNote(
    const juce::String& noteId,
    double newStartBeat,
    int newPitch)
{
    auto* note = findNote(noteId);

    if (note == nullptr ||
        newStartBeat < 0.0 ||
        newPitch < 0 || newPitch > 127)
        return false;

    note->startBeat = quantizeBeat(newStartBeat);
    note->pitch = newPitch;
    return true;
}

bool AdvancedPianoRollEngine::resizeNote(
    const juce::String& noteId,
    double newLengthBeats)
{
    auto* note = findNote(noteId);

    if (note == nullptr || newLengthBeats <= 0.0)
        return false;

    note->lengthBeats = juce::jmax(
        quantization, quantizeBeat(newLengthBeats));

    return true;
}

bool AdvancedPianoRollEngine::setVelocity(
    const juce::String& noteId,
    int velocity)
{
    auto* note = findNote(noteId);

    if (note == nullptr)
        return false;

    note->velocity = juce::jlimit(1, 127, velocity);
    return true;
}

bool AdvancedPianoRollEngine::setQuantization(double beatDivision)
{
    if (beatDivision <= 0.0 || beatDivision > 16.0)
        return false;

    quantization = beatDivision;
    return true;
}

double AdvancedPianoRollEngine::getQuantization() const
{
    return quantization;
}

double AdvancedPianoRollEngine::quantizeBeat(double beat) const
{
    return std::round(beat / quantization) * quantization;
}

void AdvancedPianoRollEngine::quantizeAllNotes()
{
    for (auto& note : notes)
    {
        note.startBeat = quantizeBeat(note.startBeat);
        note.lengthBeats = juce::jmax(
            quantization, quantizeBeat(note.lengthBeats));
    }
}

void AdvancedPianoRollEngine::selectAll(bool selected)
{
    for (auto& note : notes)
        note.selected = selected;
}

void AdvancedPianoRollEngine::createChord(
    int rootPitch,
    const std::vector<int>& intervals,
    double startBeat,
    double lengthBeats,
    int velocity)
{
    for (const int interval : intervals)
    {
        const int pitch = rootPitch + interval;

        if (pitch >= 0 && pitch <= 127)
            addNote(pitch, startBeat, lengthBeats, velocity);
    }
}

juce::MidiMessageSequence
AdvancedPianoRollEngine::createMidiSequence() const
{
    juce::MidiMessageSequence sequence;

    for (const auto& note : notes)
    {
        // This sequence uses beats as its internal time unit.
        auto on = juce::MidiMessage::noteOn(
            note.channel, note.pitch,
            static_cast<juce::uint8>(note.velocity));

        auto off = juce::MidiMessage::noteOff(
            note.channel, note.pitch);

        on.setTimeStamp(note.startBeat);
        off.setTimeStamp(note.startBeat + note.lengthBeats);

        sequence.addEvent(on);
        sequence.addEvent(off);
    }

    sequence.sort();
    return sequence;
}

const std::vector<AdvancedPianoRollEngine::Note>&
AdvancedPianoRollEngine::getNotes() const
{
    return notes;
}

int AdvancedPianoRollEngine::getNoteCount() const
{
    return static_cast<int>(notes.size());
}

void AdvancedPianoRollEngine::clear()
{
    notes.clear();
}


// ============================================================
// STEP 40 — VIRTUAL INSTRUMENT RACK
// ============================================================

VirtualInstrumentRack::VirtualInstrumentRack()
{
    juce::addDefaultFormatsToManager(formatManager);
}

VirtualInstrumentRack::~VirtualInstrumentRack()
{
    unloadInstrument();
}

void VirtualInstrumentRack::initialize(
    double newSampleRate,
    int newBlockSize)
{
    if (newSampleRate <= 0.0 || newBlockSize <= 0)
        return;

    sampleRate = newSampleRate;
    maximumBlockSize = newBlockSize;
}

bool VirtualInstrumentRack::loadInstrument(
    const juce::PluginDescription& description,
    juce::String& error)
{
    unloadInstrument();

    if (!description.isInstrument)
    {
        error = "The selected plugin is not identified as an instrument.";
        return false;
    }

    auto instance = formatManager.createPluginInstance(
        description,
        sampleRate,
        maximumBlockSize,
        error);

    if (instance == nullptr)
        return false;

    instance->prepareToPlay(sampleRate, maximumBlockSize);

    instrument = std::move(instance);

    instrumentInfo.id = juce::Uuid().toString();
    instrumentInfo.name = description.name;
    instrumentInfo.manufacturer = description.manufacturerName;
    instrumentInfo.loaded = true;
    instrumentInfo.enabled = true;

    enabled.store(true);
    error.clear();

    return true;
}

void VirtualInstrumentRack::unloadInstrument()
{
    if (instrument != nullptr)
    {
        instrument->releaseResources();
        instrument.reset();
    }

    instrumentInfo = {};
}

bool VirtualInstrumentRack::isInstrumentLoaded() const
{
    return instrument != nullptr;
}

VirtualInstrumentRack::InstrumentInfo
VirtualInstrumentRack::getInstrumentInfo() const
{
    return instrumentInfo;
}

void VirtualInstrumentRack::setEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
    instrumentInfo.enabled = shouldEnable;
}

bool VirtualInstrumentRack::isEnabled() const
{
    return enabled.load();
}

void VirtualInstrumentRack::processBlock(
    juce::AudioBuffer<float>& audio,
    juce::MidiBuffer& midi)
{
    if (instrument == nullptr || !enabled.load())
    {
        audio.clear();
        return;
    }

    instrument->processBlock(audio, midi);
}

juce::AudioPluginFormatManager&
VirtualInstrumentRack::getFormatManager()
{
    return formatManager;
}

juce::KnownPluginList&
VirtualInstrumentRack::getKnownPluginList()
{
    return knownPlugins;
}
