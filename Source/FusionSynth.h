#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
// FusionDAW - FusionSynth (Step 54)
//
// Built-in polyphonic synthesizer, so Fusion DAW makes sound with
// NO plugins loaded and NO sample files on disk. It wraps a
// juce::Synthesiser with a custom oscillator voice:
//
//   - two oscillators per voice (sine / triangle / saw / square,
//     saw and square are PolyBLEP anti-aliased)
//   - the second oscillator can be detuned and blended in
//   - a one-pole low-pass filter per voice (a state-variable
//     filter is the obvious upgrade path)
//   - an ADSR amplitude envelope per voice
//
// Five presets cover the bread-and-butter sounds: Keys, Bass, Pad,
// Lead and Pluck. A preset is snapshotted into a voice when its
// note starts, so changing preset mid-note never corrupts a
// sounding voice.
//
// processBlock() is ADDITIVE: it renders into the handed buffer
// without clearing it (juce::Synthesiser::renderNextBlock adds).
// That matches the summing path in MIDIInstrumentIntegration,
// where each source renders into a cleared scratch buffer and the
// results are summed. Velocity scales voice level; the master
// volume is read from an atomic so it can move while playing.
//==============================================================================

class FusionSynth
{
public:
    enum class Preset
    {
        Keys = 0,
        Bass,
        Pad,
        Lead,
        Pluck,
        NumPresets
    };

    FusionSynth();
    ~FusionSynth();

    void prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void releaseResources();

    void setPreset(Preset preset);
    Preset getPreset() const;

    static juce::String getPresetName(Preset preset);
    juce::String getPresetName() const;

    void setVolume(float volume);
    float getVolume() const;

    // Renders the MIDI into the buffer, ADDING to whatever is
    // already there. The buffer is never cleared by this call.
    void processBlock(juce::AudioBuffer<float>& buffer,
                      const juce::MidiBuffer& midiMessages);

    void allNotesOff();

    int getNumActiveVoices() const;

private:
    enum class Wave
    {
        Sine,
        Triangle,
        Saw,
        Square
    };

    struct PresetConfig
    {
        Wave oscA = Wave::Triangle;
        Wave oscB = Wave::Sine;
        float oscBMix = 0.0f;
        float oscBDetuneCents = 0.0f;
        float filterCutoff = 4000.0f;
        juce::ADSR::Parameters adsr { 0.01f, 0.3f, 0.5f, 0.3f };
        float level = 0.5f;
    };

    static PresetConfig getPresetConfig(Preset preset);

    class SynthSound : public juce::SynthesiserSound
    {
    public:
        bool appliesToNote(int) override { return true; }
        bool appliesToChannel(int) override { return true; }
    };

    class SynthVoice : public juce::SynthesiserVoice
    {
    public:
        SynthVoice(std::atomic<int>* presetIndex,
                   std::atomic<float>* masterVolume);

        bool canPlaySound(juce::SynthesiserSound* sound) override;

        void startNote(int midiNoteNumber, float velocity,
                       juce::SynthesiserSound* sound,
                       int currentPitchWheelPosition) override;

        void stopNote(float velocity, bool allowTailOff) override;

        void pitchWheelMoved(int newPitchWheelValue) override;

        void controllerMoved(int controllerNumber,
                             int newControllerValue) override;

        void renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                             int startSample, int numSamples) override;

    private:
        static float oscSample(Wave wave, double phase,
                               double phaseIncrement);
        static double polyBlep(double phase, double phaseIncrement);

        std::atomic<int>* presetIndex = nullptr;
        std::atomic<float>* masterVolume = nullptr;

        PresetConfig config;
        juce::ADSR adsr;

        double phaseA = 0.0;
        double phaseB = 0.0;
        double baseFrequency = 440.0;
        double currentIncrement = 0.0;
        double detuneRatio = 1.0;

        float level = 0.0f;
        float filterState = 0.0f;
        float filterCoeff = 1.0f;
    };

    juce::Synthesiser synthesiser;

    std::atomic<int> currentPreset {
        static_cast<int>(Preset::Keys) };
    std::atomic<float> volume { 0.8f };

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FusionSynth)
};
