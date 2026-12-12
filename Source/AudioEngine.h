#pragma once

#include <JuceHeader.h>
#include <atomic>

#include "AudioPlaybackEngine.h"
#include "FusionAudioGraph.h"
#include "IOPathResolver.h"

class RecordingEngine;
class MultitrackRecorder;
class Mixer;
class ProfessionalMixer;
class MIDIInstrumentIntegration;
class TransportController;
class AutomationDriver;

class AudioEngine : public juce::AudioIODeviceCallback
{
public:
    AudioEngine();
    ~AudioEngine() override;

    bool initialize();
    void shutdown();

    void setRecordingEngine(RecordingEngine* engine);

    // Completion Item 2: the multitrack recorder. While it is
    // recording it takes over the callback's recording branch -
    // each armed track is fed only its own resolved input path's
    // channels - and the single all-inputs RecordingEngine above
    // is not fed. When it is not recording, the single-take path
    // runs exactly as before.
    void setMultitrackRecorder(MultitrackRecorder* recorder);

    void setMixer(Mixer* mixer);
    void setPlaybackEngine(AudioPlaybackEngine* engine);

    // Core Integration: binding a ProfessionalMixer switches
    // the callback to the integrated path - per-track playback
    // renders through ProfessionalMixer's channels (insert chain
    // -> MixerEngine gain/pan/mute/solo -> sends) and
    // FusionAudioGraph stays the mandatory final stage. The
    // bare Mixer binding above remains only for the standalone
    // engine configuration (used by the recording test target);
    // the live window binds ProfessionalMixer and never the bare
    // Mixer, so the app has exactly one sounding mixer path.
    void setProfessionalMixer(ProfessionalMixer* mixer);

    // Core Integration: the Step 48 MIDI/instrument integration
    // rendered into one mixer channel during playback, clocked
    // from the same transport position as the audio tracks.
    void setMidiIntegration(MIDIInstrumentIntegration* integration);
    void setMidiChannelIndex(int channel);

    // Core Integration (item B): the transport becomes the one
    // position/tempo authority. Binding it enables its engine
    // clock drive (its wall-clock timer stops advancing the
    // position) and this engine seeks the playback engine and
    // the MIDI integration from it every block and advances it
    // by the block's samples.
    void setTransportController(TransportController* controller);

    // Core Integration (item A): automation lanes bound in the
    // driver are evaluated at the transport position each block
    // and applied to the ProfessionalMixer channels.
    void setAutomationDriver(AutomationDriver* driver);

    // Audio Engine pass (audit item 1): the I/O Setup model is
    // resolved and consumed by the callback. Recording captures
    // the resolved input paths' device channels (in mapping
    // order); playback is written to the resolved main output
    // path's device channels. Until this is called the engine
    // keeps its legacy behaviour (all active input channels
    // captured, mix on every output channel); with the factory
    // default configuration the resolved mapping is identical to
    // that legacy behaviour on a stereo device.
    void setIOConfiguration(const IOConfiguration& configuration);

    // The number of channels the recorder will actually receive
    // per block: the resolved capture count when an I/O
    // configuration is set, otherwise the device's active input
    // count (0 when no device is running). Recording callers must
    // start the recorder with this count.
    int getRecordingChannelCount();

    IOPathResolver& getIOPathResolver();

    void audioDeviceIOCallbackWithContext(
        const float* const* inputChannelData,
        int numInputChannels,
        float* const* outputChannelData,
        int numOutputChannels,
        int numSamples,
        const juce::AudioIODeviceCallbackContext& context
    ) override;

    void audioDeviceAboutToStart(
        juce::AudioIODevice* device
    ) override;

    void audioDeviceStopped() override;

    void startPlayback();
    void stopPlayback();

    void startRecording();
    void stopRecording();

    bool isPlaying() const;
    bool isRecording() const;

    double getSampleRate() const;
    int getBufferSize() const;

    float getInputPeak(int channel) const;
    float getOutputPeak(int channel) const;
    bool isInputClipping(int channel) const;

    void resetInputClipping(int channel);
    void resetAllInputClipping();

    juce::AudioDeviceManager& getDeviceManager();

    // Step 56: the unified audio graph is the mandatory final
    // stage of the playback path (playback -> mixer -> graph).
    // Its master volume, mute and meters are the ones the UI
    // reads and drives.
    FusionAudioGraph& getAudioGraph();

private:
    juce::AudioDeviceManager deviceManager;

    RecordingEngine* recordingEngine = nullptr;
    MultitrackRecorder* multitrackRecorder = nullptr;
    Mixer* mixer = nullptr;
    AudioPlaybackEngine* playbackEngine = nullptr;

    ProfessionalMixer* professionalMixer = nullptr;
    MIDIInstrumentIntegration* midiIntegration = nullptr;
    TransportController* transport = nullptr;
    AutomationDriver* automationDriver = nullptr;

    std::atomic<int> midiChannelIndex { -1 };

    FusionAudioGraph audioGraph;
    juce::MidiBuffer graphMidiBuffer;

    juce::AudioBuffer<float> inputBuffer;

    // Audio Engine pass: named-path consumption. The resolver's
    // snapshot is loaded once per callback; captureBuffer holds
    // the mapped capture channels (sized to the maximum device
    // channel count so a configuration change never reallocates
    // on the audio thread) and mixScratch holds the rendered mix
    // before it is copied onto the main output path's channels.
    IOPathResolver ioPathResolver;
    juce::AudioBuffer<float> captureBuffer;
    juce::AudioBuffer<float> mixScratch;

    // Feeds the recorder from the resolved capture mapping:
    // capture channel i is copied from the mapped device channel,
    // or silence when the device does not provide that channel.
    void submitMappedCapture(
        const float* const* inputChannelData,
        int numInputChannels,
        int numSamples,
        const IOPathResolver::Snapshot& snapshot
    );

    // Integrated-path scratch (sized in audioDeviceAboutToStart).
    juce::AudioBuffer<float> trackScratch;
    juce::AudioBuffer<float> midiScratch;
    juce::MidiBuffer midiInScratch;
    juce::MidiBuffer midiOutScratch;

    // The integrated playback path: automation -> per-track
    // renders -> MIDI instruments -> ProfessionalMixer ->
    // (the caller then runs the graph as the final stage).
    void renderIntegratedBlock(
        juce::AudioBuffer<float>& outputBuffer,
        int numSamples
    );

    std::atomic<bool> playing { false };
    std::atomic<bool> recording { false };

    std::atomic<double> sampleRate { 44100.0 };
    std::atomic<int> bufferSize { 512 };

    static constexpr int maximumMeterChannels = 64;

    std::atomic<float> inputPeaks[maximumMeterChannels];
    std::atomic<float> outputPeaks[maximumMeterChannels];
    std::atomic<bool> inputClipping[maximumMeterChannels];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)
};
