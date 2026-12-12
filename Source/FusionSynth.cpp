#include "FusionSynth.h"

#include <cmath>

namespace
{
    constexpr int numSynthVoices = 16;
}

//==============================================================================
FusionSynth::FusionSynth()
{
    for (int i = 0; i < numSynthVoices; ++i)
        synthesiser.addVoice(
            new SynthVoice(&currentPreset, &volume));

    synthesiser.addSound(new SynthSound());
    synthesiser.setNoteStealingEnabled(true);
}

FusionSynth::~FusionSynth() = default;

void FusionSynth::prepare(
    double sampleRate, int maximumBlockSize, int /*channels*/)
{
    if (sampleRate <= 0.0 || maximumBlockSize <= 0)
        return;

    currentSampleRate = sampleRate;
    synthesiser.setCurrentPlaybackSampleRate(sampleRate);
}

void FusionSynth::releaseResources()
{
    allNotesOff();
}

void FusionSynth::setPreset(Preset preset)
{
    currentPreset.store(
        juce::jlimit(0, static_cast<int>(Preset::NumPresets) - 1,
                     static_cast<int>(preset)));
}

FusionSynth::Preset FusionSynth::getPreset() const
{
    return static_cast<Preset>(currentPreset.load());
}

juce::String FusionSynth::getPresetName(Preset preset)
{
    switch (preset)
    {
        case Preset::Keys:  return "Keys";
        case Preset::Bass:  return "Bass";
        case Preset::Pad:   return "Pad";
        case Preset::Lead:  return "Lead";
        case Preset::Pluck: return "Pluck";
        case Preset::NumPresets: break;
    }

    return "Keys";
}

juce::String FusionSynth::getPresetName() const
{
    return getPresetName(getPreset());
}

void FusionSynth::setVolume(float newVolume)
{
    volume.store(juce::jlimit(0.0f, 1.5f, newVolume));
}

float FusionSynth::getVolume() const
{
    return volume.load();
}

void FusionSynth::processBlock(
    juce::AudioBuffer<float>& buffer,
    const juce::MidiBuffer& midiMessages)
{
    if (buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    // renderNextBlock ADDS into the buffer - it never clears it.
    synthesiser.renderNextBlock(
        buffer, midiMessages, 0, buffer.getNumSamples());
}

void FusionSynth::allNotesOff()
{
    synthesiser.allNotesOff(0, false);
}

int FusionSynth::getNumActiveVoices() const
{
    int active = 0;

    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (synthesiser.getVoice(i)->getCurrentlyPlayingNote() >= 0)
            ++active;
    }

    return active;
}

FusionSynth::PresetConfig FusionSynth::getPresetConfig(Preset preset)
{
    PresetConfig config;

    switch (preset)
    {
        case Preset::Keys:
            config.oscA = Wave::Triangle;
            config.oscB = Wave::Sine;
            config.oscBMix = 0.30f;
            config.oscBDetuneCents = 0.0f;
            config.filterCutoff = 4000.0f;
            config.adsr = { 0.005f, 0.40f, 0.40f, 0.30f };
            config.level = 0.55f;
            break;

        case Preset::Bass:
            config.oscA = Wave::Sine;
            config.oscB = Wave::Square;
            config.oscBMix = 0.35f;
            config.oscBDetuneCents = 0.0f;
            config.filterCutoff = 900.0f;
            config.adsr = { 0.003f, 0.25f, 0.60f, 0.15f };
            config.level = 0.70f;
            break;

        case Preset::Pad:
            config.oscA = Wave::Saw;
            config.oscB = Wave::Saw;
            config.oscBMix = 0.50f;
            config.oscBDetuneCents = 7.0f;
            config.filterCutoff = 1800.0f;
            config.adsr = { 0.60f, 0.80f, 0.70f, 1.50f };
            config.level = 0.35f;
            break;

        case Preset::Lead:
            config.oscA = Wave::Square;
            config.oscB = Wave::Saw;
            config.oscBMix = 0.30f;
            config.oscBDetuneCents = 4.0f;
            config.filterCutoff = 5000.0f;
            config.adsr = { 0.010f, 0.20f, 0.80f, 0.20f };
            config.level = 0.45f;
            break;

        case Preset::Pluck:
            config.oscA = Wave::Saw;
            config.oscB = Wave::Triangle;
            config.oscBMix = 0.30f;
            config.oscBDetuneCents = 0.0f;
            config.filterCutoff = 3000.0f;
            config.adsr = { 0.002f, 0.18f, 0.0f, 0.10f };
            config.level = 0.55f;
            break;

        case Preset::NumPresets:
            break;
    }

    return config;
}

//==============================================================================
FusionSynth::SynthVoice::SynthVoice(
    std::atomic<int>* presetIndexToUse,
    std::atomic<float>* masterVolumeToUse)
    : presetIndex(presetIndexToUse),
      masterVolume(masterVolumeToUse)
{
}

bool FusionSynth::SynthVoice::canPlaySound(
    juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*>(sound) != nullptr;
}

void FusionSynth::SynthVoice::startNote(
    int midiNoteNumber, float velocity,
    juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    config = getPresetConfig(
        static_cast<Preset>(presetIndex->load()));

    baseFrequency =
        juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);

    detuneRatio = std::pow(
        2.0, static_cast<double>(config.oscBDetuneCents) / 1200.0);

    level = velocity * config.level;

    phaseA = 0.0;
    phaseB = 0.0;
    filterState = 0.0f;

    const double sampleRate = getSampleRate();

    filterCoeff = static_cast<float>(
        1.0 - std::exp(-2.0 * juce::MathConstants<double>::pi *
                       static_cast<double>(config.filterCutoff) /
                       sampleRate));

    adsr.setSampleRate(sampleRate);
    adsr.setParameters(config.adsr);
    adsr.noteOn();

    pitchWheelMoved(currentPitchWheelPosition);
}

void FusionSynth::SynthVoice::stopNote(
    float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();
    }
    else
    {
        adsr.reset();
        clearCurrentNote();
    }
}

void FusionSynth::SynthVoice::pitchWheelMoved(
    int newPitchWheelValue)
{
    // Pitch wheel range is +/- 2 semitones around the note.
    const double bendSemitones =
        (static_cast<double>(newPitchWheelValue) - 8192.0) /
        8192.0 * 2.0;

    currentIncrement =
        baseFrequency *
        std::pow(2.0, bendSemitones / 12.0) / getSampleRate();
}

void FusionSynth::SynthVoice::controllerMoved(
    int /*controllerNumber*/, int /*newControllerValue*/)
{
}

double FusionSynth::SynthVoice::polyBlep(
    double phase, double phaseIncrement)
{
    if (phaseIncrement <= 0.0)
        return 0.0;

    if (phase < phaseIncrement)
    {
        const double t = phase / phaseIncrement;
        return t + t - t * t - 1.0;
    }

    if (phase > 1.0 - phaseIncrement)
    {
        const double t = (phase - 1.0) / phaseIncrement;
        return t * t + t + t + 1.0;
    }

    return 0.0;
}

float FusionSynth::SynthVoice::oscSample(
    Wave wave, double phase, double phaseIncrement)
{
    switch (wave)
    {
        case Wave::Sine:
            return static_cast<float>(std::sin(
                2.0 * juce::MathConstants<double>::pi * phase));

        case Wave::Triangle:
            return static_cast<float>(
                phase < 0.5 ? 4.0 * phase - 1.0
                            : 3.0 - 4.0 * phase);

        case Wave::Saw:
        {
            const double value = 2.0 * phase - 1.0;
            return static_cast<float>(
                value - polyBlep(phase, phaseIncrement));
        }

        case Wave::Square:
        {
            const double value = phase < 0.5 ? 1.0 : -1.0;
            double oppositePhase = phase + 0.5;

            if (oppositePhase >= 1.0)
                oppositePhase -= 1.0;

            return static_cast<float>(
                value + polyBlep(phase, phaseIncrement)
                      - polyBlep(oppositePhase, phaseIncrement));
        }
    }

    return 0.0f;
}

void FusionSynth::SynthVoice::renderNextBlock(
    juce::AudioBuffer<float>& outputBuffer,
    int startSample, int numSamples)
{
    if (!adsr.isActive())
    {
        clearCurrentNote();
        return;
    }

    const int numChannels = outputBuffer.getNumChannels();
    const float master = masterVolume->load();

    for (int i = 0; i < numSamples; ++i)
    {
        if (!adsr.isActive())
        {
            clearCurrentNote();
            break;
        }

        const float envelope = adsr.getNextSample();

        const double phaseIncrementB =
            currentIncrement * detuneRatio;

        float sample = oscSample(
            config.oscA, phaseA, currentIncrement);

        if (config.oscBMix > 0.0f)
        {
            sample += config.oscBMix * oscSample(
                config.oscB, phaseB, phaseIncrementB);
        }

        phaseA += currentIncrement;
        if (phaseA >= 1.0)
            phaseA -= 1.0;

        phaseB += phaseIncrementB;
        if (phaseB >= 1.0)
            phaseB -= 1.0;

        sample *= envelope * level;

        filterState += filterCoeff * (sample - filterState);

        const float output = filterState * master;

        for (int channel = 0; channel < numChannels; ++channel)
            outputBuffer.addSample(channel, startSample + i, output);
    }
}
