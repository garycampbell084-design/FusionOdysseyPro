#include "MIDIInstrumentIntegration.h"

MIDIInstrumentIntegration::MIDIInstrumentIntegration()
{
    // Core Integration fix: MIDIRoutingEngine forwards events
    // only through configured routes and starts with none, which
    // made the whole integration silent by default - clips
    // played, but no instrument ever received a note unless the
    // host knew to configure a route first. Install the default
    // pass-through route (any input channel -> channel 1, no
    // transpose, unity velocity) so the integration sounds out
    // of the box; hosts can still replace route 0 or add more
    // routes for splits and transposition.
    MIDIRoutingEngine::Route defaultRoute;
    routingEngine.setRoute(0, defaultRoute);
}

MIDIInstrumentIntegration::~MIDIInstrumentIntegration()
{
    releaseResources();
}

void MIDIInstrumentIntegration::prepare(
    double sampleRate,
    int maximumExpectedBlockSize)
{
    if (sampleRate <= 0.0 || maximumExpectedBlockSize <= 0)
        return;

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;

    playbackEngine.prepare(sampleRate, maximumBlockSize);

    samplerEngine.prepare(sampleRate, maximumBlockSize, 2);

    if (builtinSynth != nullptr)
        builtinSynth->prepare(sampleRate, maximumBlockSize, 2);

    instrumentRack.initialize(sampleRate, maximumBlockSize);

    instrumentEngine.initialize(sampleRate, maximumBlockSize);
    instrumentEngine.prepareToPlay(sampleRate, maximumBlockSize);

    scratchAudio.setSize(2, maximumBlockSize);
}

void MIDIInstrumentIntegration::releaseResources()
{
    samplerEngine.releaseResources();
}

//==============================================================================
// Transport / tempo
//==============================================================================

void MIDIInstrumentIntegration::setTempo(double bpm)
{
    playbackEngine.setTempo(bpm);
    drumSequencer.setTempo(bpm);
}

double MIDIInstrumentIntegration::getTempo() const
{
    return playbackEngine.getTempo();
}

void MIDIInstrumentIntegration::setPositionInBeats(double beats)
{
    playbackEngine.setPositionInBeats(beats);
    drumPositionBeats = juce::jmax(0.0, beats);
}

double MIDIInstrumentIntegration::getPositionInBeats() const
{
    return playbackEngine.getPositionInBeats();
}

void MIDIInstrumentIntegration::startPlayback()
{
    playbackEngine.startPlayback();
}

void MIDIInstrumentIntegration::stopPlayback()
{
    playbackEngine.stopPlayback();
}

bool MIDIInstrumentIntegration::isPlaying() const
{
    return playbackEngine.isPlaying();
}

//==============================================================================
// Sequence loading
//==============================================================================

bool MIDIInstrumentIntegration::loadSequence(
    const juce::MidiMessageSequence& sequence,
    double startBeat,
    double lengthInBeats)
{
    return playbackEngine.addMIDIClip(
        sequence, startBeat, lengthInBeats);
}

bool MIDIInstrumentIntegration::loadNotes(
    const AdvancedPianoRollEngine& noteEngine)
{
    if (noteEngine.getNoteCount() <= 0)
        return false;

    double lengthBeats = 0.0;

    for (const auto& note : noteEngine.getNotes())
    {
        lengthBeats = juce::jmax(
            lengthBeats,
            note.startBeat + note.lengthBeats
        );
    }

    return playbackEngine.addMIDIClip(
        noteEngine.createMidiSequence(),
        0.0,
        lengthBeats
    );
}

bool MIDIInstrumentIntegration::loadNotes(
    const PianoRollEditor& editor)
{
    if (editor.getNotes().empty())
        return false;

    double lengthBeats = 0.0;

    for (const auto& note : editor.getNotes())
    {
        lengthBeats = juce::jmax(
            lengthBeats,
            note.startBeat + note.lengthBeats
        );
    }

    return playbackEngine.addMIDIClip(
        editor.createMidiSequence(),
        0.0,
        lengthBeats
    );
}

void MIDIInstrumentIntegration::clearSequences()
{
    playbackEngine.clearClips();
}

//==============================================================================
// Source enabling
//==============================================================================

void MIDIInstrumentIntegration::setDrumsEnabled(bool enabled)
{
    drumsEnabled.store(enabled);
}

bool MIDIInstrumentIntegration::isDrumsEnabled() const
{
    return drumsEnabled.load();
}

void MIDIInstrumentIntegration::setSamplerEnabled(bool enabled)
{
    samplerEnabled.store(enabled);
}

bool MIDIInstrumentIntegration::isSamplerEnabled() const
{
    return samplerEnabled.load();
}

void MIDIInstrumentIntegration::setBuiltinSynth(FusionSynth* synth)
{
    builtinSynth = synth;

    // If prepare() already ran, bring the synth up with the same
    // settings the other engines got.
    if (builtinSynth != nullptr && maximumBlockSize > 0)
        builtinSynth->prepare(
            currentSampleRate, maximumBlockSize, 2);
}

FusionSynth* MIDIInstrumentIntegration::getBuiltinSynth() const
{
    return builtinSynth;
}

void MIDIInstrumentIntegration::setSynthEnabled(bool enabled)
{
    synthEnabled.store(enabled);
}

bool MIDIInstrumentIntegration::isSynthEnabled() const
{
    return synthEnabled.load();
}

//==============================================================================
// Processing
//==============================================================================

void MIDIInstrumentIntegration::processBlock(
    juce::AudioBuffer<float>& audio,
    const juce::MidiBuffer& midiIn,
    juce::MidiBuffer& midiOut)
{
    const int numSamples = audio.getNumSamples();

    audio.clear();
    midiOut.clear();

    if (numSamples <= 0 || numSamples > maximumBlockSize)
        return;

    // 1. Scheduled clips (sample-accurate inside the block).
    generatedMidi.clear();
    playbackEngine.processBlock(generatedMidi, numSamples);

    // 2. Drum pattern for this block (also sample-accurate).
    drumMidi.clear();

    if (drumsEnabled.load())
    {
        drumSequencer.generateMidi(
            drumMidi,
            0,
            numSamples,
            currentSampleRate,
            drumPositionBeats
        );
    }

    // The drum position advances with the same clock the playback
    // engine uses, so patterns stay aligned with the clips.
    if (playbackEngine.isPlaying())
    {
        const double samplesPerBeat =
            currentSampleRate * 60.0 /
            juce::jmax(1.0, playbackEngine.getTempo());

        drumPositionBeats +=
            static_cast<double>(numSamples) / samplesPerBeat;
    }

    // 3. Merge live input, clips and drums.
    combinedMidi.clear();
    combinedMidi.addEvents(midiIn, 0, -1, 0);
    combinedMidi.addEvents(generatedMidi, 0, -1, 0);
    combinedMidi.addEvents(drumMidi, 0, -1, 0);

    // 4. Routing transforms (channel, transpose, velocity).
    routedMidi.clear();
    routingEngine.process(combinedMidi, routedMidi, 0, numSamples);

    midiOut.addEvents(routedMidi, 0, -1, 0);

    // 5. Instruments and sampler. Each renders into the scratch
    //    buffer first: the rack and the instrument engine clear the
    //    buffer they are handed when no instrument is loaded, so
    //    they must never be given the mix buffer directly. The
    //    scratch is sized to this block (reusing its allocation) so
    //    sample-based voices advance by the real block length.
    scratchAudio.setSize(2, numSamples, false, true, true);

    const int channels = juce::jmin(2, audio.getNumChannels());

    if (instrumentRack.isInstrumentLoaded() &&
        instrumentRack.isEnabled())
    {
        instrumentMidi.clear();
        instrumentMidi.addEvents(routedMidi, 0, -1, 0);

        scratchAudio.clear();
        instrumentRack.processBlock(scratchAudio, instrumentMidi);

        for (int ch = 0; ch < channels; ++ch)
            audio.addFrom(ch, 0, scratchAudio, ch, 0, numSamples);
    }

    if (instrumentEngine.isInstrumentLoaded() &&
        instrumentEngine.isInstrumentEnabled())
    {
        instrumentMidi.clear();
        instrumentMidi.addEvents(routedMidi, 0, -1, 0);

        scratchAudio.clear();
        instrumentEngine.processBlock(scratchAudio, instrumentMidi);

        for (int ch = 0; ch < channels; ++ch)
            audio.addFrom(ch, 0, scratchAudio, ch, 0, numSamples);
    }

    if (samplerEnabled.load())
    {
        // The sampler clears and renders its own output buffer.
        scratchAudio.clear();
        samplerEngine.processBlock(scratchAudio, routedMidi);

        for (int ch = 0; ch < channels; ++ch)
            audio.addFrom(ch, 0, scratchAudio, ch, 0, numSamples);
    }

    if (builtinSynth != nullptr && synthEnabled.load())
    {
        // The synth renders ADDITIVELY, so it gets the cleared
        // scratch buffer and its output is summed like the rest.
        scratchAudio.clear();
        builtinSynth->processBlock(scratchAudio, routedMidi);

        for (int ch = 0; ch < channels; ++ch)
            audio.addFrom(ch, 0, scratchAudio, ch, 0, numSamples);
    }
}

//==============================================================================
// Engine access
//==============================================================================

MIDIPlaybackEngine&
MIDIInstrumentIntegration::getPlaybackEngine()
{
    return playbackEngine;
}

MIDIRoutingEngine&
MIDIInstrumentIntegration::getRoutingEngine()
{
    return routingEngine;
}

DrumSequencer& MIDIInstrumentIntegration::getDrumSequencer()
{
    return drumSequencer;
}

SamplerEngine& MIDIInstrumentIntegration::getSamplerEngine()
{
    return samplerEngine;
}

VirtualInstrumentRack&
MIDIInstrumentIntegration::getInstrumentRack()
{
    return instrumentRack;
}

InstrumentEngine&
MIDIInstrumentIntegration::getInstrumentEngine()
{
    return instrumentEngine;
}
