#include "AudioEngine.h"
#include "RecordingEngine.h"
#include "MultitrackRecorder.h"
#include "Mixer.h"
#include "ProfessionalMixer.h"
#include "MIDIInstrumentIntegration.h"
#include "TransportController.h"
#include "AutomationDriver.h"

//==============================================================
// Constructor
//==============================================================

AudioEngine::AudioEngine()
{
    for (int i = 0; i < maximumMeterChannels; ++i)
    {
        inputPeaks[i].store(0.0f);
        outputPeaks[i].store(0.0f);
        inputClipping[i].store(false);
    }
}

AudioEngine::~AudioEngine()
{
    shutdown();
}

//==============================================================
// Initialize
//==============================================================

bool AudioEngine::initialize()
{
    shutdown();

    const juce::String error = deviceManager.initialise(
        2,
        2,
        nullptr,
        true
    );

    deviceManager.addAudioCallback(this);

    if (error.isNotEmpty())
    {
        DBG("Audio initialization failed: " + error);
        return false;
    }

    return deviceManager.getCurrentAudioDevice() != nullptr;
}

//==============================================================
// Shutdown
//==============================================================

void AudioEngine::shutdown()
{
    playing.store(false);
    recording.store(false);

    audioGraph.setPlaying(false);
    audioGraph.release();

    deviceManager.removeAudioCallback(this);
    deviceManager.closeAudioDevice();

    inputBuffer.setSize(0, 0);
    captureBuffer.setSize(0, 0);
    mixScratch.setSize(0, 0);
}

//==============================================================
// Connections
//==============================================================

void AudioEngine::setRecordingEngine(RecordingEngine* engine)
{
    recordingEngine = engine;
}

void AudioEngine::setMultitrackRecorder(MultitrackRecorder* recorder)
{
    multitrackRecorder = recorder;
}

void AudioEngine::setMixer(Mixer* newMixer)
{
    mixer = newMixer;
}

void AudioEngine::setPlaybackEngine(AudioPlaybackEngine* engine)
{
    playbackEngine = engine;
}

void AudioEngine::setProfessionalMixer(ProfessionalMixer* newMixer)
{
    professionalMixer = newMixer;
}

void AudioEngine::setMidiIntegration(
    MIDIInstrumentIntegration* integration)
{
    midiIntegration = integration;
}

void AudioEngine::setMidiChannelIndex(int channel)
{
    midiChannelIndex.store(channel);
}

void AudioEngine::setTransportController(
    TransportController* controller)
{
    transport = controller;

    if (transport != nullptr)
    {
        // The engine's sample clock drives the position from
        // now on; the transport's wall-clock timer must not
        // advance it as well (item B).
        transport->setEngineClockDrive(true);
    }
}

void AudioEngine::setAutomationDriver(AutomationDriver* driver)
{
    automationDriver = driver;
}

//==============================================================
// I/O Setup consumption (Audio Engine pass, audit item 1)
//==============================================================

void AudioEngine::setIOConfiguration(
    const IOConfiguration& configuration)
{
    ioPathResolver.setConfiguration(configuration);
}

int AudioEngine::getRecordingChannelCount()
{
    const auto snapshot = ioPathResolver.getSnapshot();

    if (snapshot != nullptr && snapshot->configured)
        return snapshot->captureChannelCount;

    auto* device = deviceManager.getCurrentAudioDevice();

    if (device != nullptr)
        return device->getActiveInputChannels()
            .countNumberOfSetBits();

    return inputBuffer.getNumChannels();
}

IOPathResolver& AudioEngine::getIOPathResolver()
{
    return ioPathResolver;
}

//==============================================================
// Audio callback
//==============================================================

void AudioEngine::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& context)
{
    juce::ignoreUnused(context);

    // Clear output buffers.

    for (int channel = 0; channel < numOutputChannels; ++channel)
    {
        if (outputChannelData[channel] != nullptr)
        {
            juce::FloatVectorOperations::clear(
                outputChannelData[channel],
                numSamples
            );
        }
    }

    // Input monitoring.

    for (int channel = 0;
         channel < juce::jmin(numInputChannels, maximumMeterChannels);
         ++channel)
    {
        if (inputChannelData[channel] == nullptr)
            continue;

        const float peak = juce::FloatVectorOperations::findMaximum(
            inputChannelData[channel],
            numSamples
        );

        const float minimum = juce::FloatVectorOperations::findMinimum(
            inputChannelData[channel],
            numSamples
        );

        const float absolutePeak = juce::jmax(
            std::abs(peak),
            std::abs(minimum)
        );

        inputPeaks[channel].store(absolutePeak);

        if (absolutePeak >= 0.999f)
            inputClipping[channel].store(true);
    }

    // Recording works independently of playback.

    // Completion Item 2: while the multitrack recorder is
    // running it owns the recording branch (per-track files from
    // per-track input paths); the single-take branch below runs
    // only when it is not.
    if (recording.load() && multitrackRecorder != nullptr &&
        multitrackRecorder->isRecording())
    {
        multitrackRecorder->processCallback(
            inputChannelData, numInputChannels, numSamples);
    }
    else if (recording.load() && recordingEngine != nullptr)
    {
        // Audio Engine pass: with an I/O configuration set, the
        // recorder is fed from the resolved capture mapping (the
        // named input paths' device channels, in mapping order);
        // without one, the legacy all-active-channels path below
        // runs unchanged.
        const auto ioSnapshot = ioPathResolver.getSnapshot();

        if (ioSnapshot != nullptr && ioSnapshot->configured)
        {
            submitMappedCapture(
                inputChannelData, numInputChannels, numSamples,
                *ioSnapshot);
        }
        else
        {
            // The preallocated input buffer may be smaller than the
            // callback block: copy in capacity-sized chunks so the
            // recorder receives the actual number of samples copied
            // (PC-side recording fix, merged in the integration pass).
            // If the input channel pointers do not match the buffer,
            // submit an invalid block so the recorder flags it.
            const int capacity = inputBuffer.getNumSamples();
            bool inputsAvailable = inputChannelData != nullptr
                                && numInputChannels == inputBuffer.getNumChannels();
            for (int channel = 0; inputsAvailable && channel < numInputChannels; ++channel)
                inputsAvailable = inputChannelData[channel] != nullptr;

            if (capacity <= 0 || ! inputsAvailable)
            {
                recordingEngine->processAudio(inputBuffer, -1);
            }
            else
            {
                for (int offset = 0; offset < numSamples; offset += capacity)
                {
                    const int samplesToCopy = juce::jmin(capacity, numSamples - offset);
                    for (int channel = 0; channel < numInputChannels; ++channel)
                        inputBuffer.copyFrom(channel, 0, inputChannelData[channel] + offset, samplesToCopy);

                    recordingEngine->processAudio(inputBuffer, samplesToCopy);
                }
            }
        }
    }

    // Playback output - ONE combined path with no bypass
    // (Step 56): the unified FusionAudioGraph is the mandatory
    // final stage - it hosts the installed processor and applies
    // the master volume / mute the UI drives, and publishes the
    // peaks the UI reads. Every sounding block passes through it.
    //
    // Core Integration: when a ProfessionalMixer is bound (the
    // live window always binds one), the stage before the graph
    // is the integrated path - per-track playback and the MIDI
    // instruments render through ProfessionalMixer's channels,
    // clocked and automated from the transport. The bare Mixer
    // stage below remains only for the standalone engine
    // configuration without a ProfessionalMixer (the recording
    // test target); the app never binds both.

    if (playing.load() && numOutputChannels > 0)
    {
        juce::AudioBuffer<float> outputBuffer(
            outputChannelData,
            numOutputChannels,
            numSamples
        );

        // Audio Engine pass: with an I/O configuration set, the
        // mix renders into the scratch buffer and is then copied
        // onto the resolved main output path's device channels
        // (the device channels outside the path were cleared at
        // the top of the callback and stay silent). Without a
        // configuration - or if a block ever exceeds the scratch
        // capacity - the render goes straight to the device
        // buffer, exactly as before.
        const auto ioSnapshot = ioPathResolver.getSnapshot();

        const bool useMappedOutput =
            ioSnapshot != nullptr && ioSnapshot->configured
            && ioSnapshot->mainOutputChannelCount > 0
            && numSamples <= mixScratch.getNumSamples()
            && numOutputChannels <= mixScratch.getNumChannels();

        juce::AudioBuffer<float> mixView;

        if (useMappedOutput)
        {
            mixScratch.clear();

            mixView = juce::AudioBuffer<float>(
                mixScratch.getArrayOfWritePointers(),
                numOutputChannels,
                numSamples
            );
        }

        juce::AudioBuffer<float>& renderTarget =
            useMappedOutput ? mixView : outputBuffer;

        if (professionalMixer != nullptr)
        {
            renderIntegratedBlock(renderTarget, numSamples);
        }
        else
        {
            if (playbackEngine != nullptr)
                playbackEngine->processBlock(renderTarget, numSamples);

            if (mixer != nullptr)
                mixer->processBlock(renderTarget);
        }

        graphMidiBuffer.clear();
        audioGraph.processBlock(renderTarget, graphMidiBuffer);

        if (useMappedOutput)
        {
            const int firstChannel = ioSnapshot->mainOutputFirstChannel;
            const int pathChannels = juce::jmin(
                ioSnapshot->mainOutputChannelCount,
                numOutputChannels);

            for (int i = 0; i < pathChannels; ++i)
            {
                const int deviceChannel = firstChannel + i;

                if (deviceChannel < 0 ||
                    deviceChannel >= numOutputChannels ||
                    outputChannelData[deviceChannel] == nullptr)
                    continue;

                juce::FloatVectorOperations::copy(
                    outputChannelData[deviceChannel],
                    mixScratch.getReadPointer(i),
                    numSamples
                );
            }
        }
    }

    // Output monitoring.

    for (int channel = 0;
         channel < juce::jmin(numOutputChannels, maximumMeterChannels);
         ++channel)
    {
        if (outputChannelData[channel] == nullptr)
            continue;

        const float peak = juce::FloatVectorOperations::findMaximum(
            outputChannelData[channel],
            numSamples
        );

        const float minimum = juce::FloatVectorOperations::findMinimum(
            outputChannelData[channel],
            numSamples
        );

        outputPeaks[channel].store(
            juce::jmax(std::abs(peak), std::abs(minimum))
        );
    }
}

//==============================================================
// Mapped recording capture (Audio Engine pass)
//
// The recorder receives exactly the resolved capture channels,
// in mapping order: capture channel i is copied from the mapped
// device channel, or silence when the device does not provide
// that channel in this callback. Chunked by the capture buffer's
// capacity, like the legacy path, so the recorder always receives
// the actual number of samples copied.
//==============================================================

void AudioEngine::submitMappedCapture(
    const float* const* inputChannelData,
    int numInputChannels,
    int numSamples,
    const IOPathResolver::Snapshot& snapshot)
{
    const int captureCount = snapshot.captureChannelCount;
    const int capacity = captureBuffer.getNumSamples();

    if (captureCount <= 0 || capacity <= 0 ||
        inputChannelData == nullptr)
    {
        // No capture path is configured (or nothing can be
        // copied): flag it to the recorder the same way the
        // legacy path flags unavailable inputs.
        recordingEngine->processAudio(inputBuffer, -1);
        return;
    }

    for (int offset = 0; offset < numSamples; offset += capacity)
    {
        const int samplesToCopy =
            juce::jmin(capacity, numSamples - offset);

        for (int captureChannel = 0;
             captureChannel < captureCount;
             ++captureChannel)
        {
            const int deviceChannel =
                snapshot.captureDeviceChannels[
                    (size_t) captureChannel];

            if (deviceChannel >= 0 &&
                deviceChannel < numInputChannels &&
                inputChannelData[deviceChannel] != nullptr)
            {
                captureBuffer.copyFrom(
                    captureChannel, 0,
                    inputChannelData[deviceChannel] + offset,
                    samplesToCopy);
            }
            else
            {
                captureBuffer.clear(
                    captureChannel, 0, samplesToCopy);
            }
        }

        juce::AudioBuffer<float> captureView(
            captureBuffer.getArrayOfWritePointers(),
            captureCount,
            samplesToCopy
        );

        recordingEngine->processAudio(captureView, samplesToCopy);
    }
}

//==============================================================
// Integrated playback path (Core Integration)
//
// One clock: the block START position and tempo are read once
// from TransportController. Automation lanes are evaluated at
// that position, the playback engine is seeked to it, the MIDI
// integration is positioned at the same instant in beats, and
// at the end of the block the transport is advanced by exactly
// this block's samples. AudioPlaybackEngine's own position
// counter survives only as the render cursor the engine seeks
// every block; MIDIPlaybackEngine's position is likewise
// re-seeked every block through the integration.
//==============================================================

void AudioEngine::renderIntegratedBlock(
    juce::AudioBuffer<float>& outputBuffer,
    int numSamples)
{
    const double currentRate = sampleRate.load();

    if (currentRate <= 0.0 || professionalMixer == nullptr)
        return;

    const int samples = juce::jmin(
        numSamples,
        trackScratch.getNumSamples()
    );

    if (samples <= 0)
        return;

    double blockStartSeconds = 0.0;
    double tempo = 120.0;

    if (transport != nullptr)
    {
        blockStartSeconds = transport->getPositionInSeconds();
        tempo = transport->getTempo();
    }
    else if (playbackEngine != nullptr)
    {
        blockStartSeconds = playbackEngine->getPlaybackPosition();
    }

    // Item A: automation moves the channel parameters for this
    // block, evaluated at the transport position.
    if (automationDriver != nullptr)
        automationDriver->applyAtTime(blockStartSeconds);

    professionalMixer->beginBlock(samples);

    // Audio tracks: each timeline lane renders through its own
    // mixer channel (inserts -> gain/pan/mute/solo -> sends).
    if (playbackEngine != nullptr)
    {
        playbackEngine->setPlaybackPosition(blockStartSeconds);

        const int trackCount = juce::jmin(
            playbackEngine->getTrackCount(),
            ProfessionalMixer::maximumChannels
        );

        for (int track = 0; track < trackCount; ++track)
        {
            trackScratch.clear();
            playbackEngine->renderTrack(trackScratch, samples, track);
            professionalMixer->processChannel(
                track, trackScratch, samples);
        }
    }

    // MIDI tracks: the Step 48 integration (FusionSynth +
    // sampler + hosted instruments) renders into its mixer
    // channel, positioned from the same transport clock.
    const int midiChannel = midiChannelIndex.load();

    if (midiIntegration != nullptr &&
        midiChannel >= 0 &&
        midiChannel < ProfessionalMixer::maximumChannels)
    {
        midiIntegration->setTempo(tempo);
        midiIntegration->setPositionInBeats(
            blockStartSeconds * tempo / 60.0);

        midiScratch.clear();
        midiInScratch.clear();
        midiOutScratch.clear();

        midiIntegration->processBlock(
            midiScratch, midiInScratch, midiOutScratch);

        professionalMixer->processChannel(
            midiChannel, midiScratch, samples);
    }

    professionalMixer->finishBlock(outputBuffer, samples);

    // Advance the single authority by this block. Without a
    // transport bound, the playback engine's cursor advances
    // instead (standalone configuration only).
    if (transport != nullptr)
    {
        transport->advanceBySamples(samples, currentRate);
    }
    else if (playbackEngine != nullptr)
    {
        playbackEngine->setPlaybackPosition(
            blockStartSeconds +
            static_cast<double>(samples) / currentRate);
    }
}

//==============================================================
// Device started
//==============================================================

void AudioEngine::audioDeviceAboutToStart(
    juce::AudioIODevice* device)
{
    if (device == nullptr)
        return;

    sampleRate.store(device->getCurrentSampleRate());
    bufferSize.store(device->getCurrentBufferSizeSamples());

    const int inputChannels =
        device->getActiveInputChannels().countNumberOfSetBits();

    const int outputChannels =
        device->getActiveOutputChannels().countNumberOfSetBits();

    inputBuffer.setSize(
        juce::jmax(1, inputChannels),
        bufferSize.load(),
        false,
        true,
        false
    );

    // Audio Engine pass: the mapped-capture buffer is sized to
    // the resolver's maximum channel count, so applying a new
    // I/O configuration never reallocates on the audio thread;
    // the mix scratch matches the device output width.
    captureBuffer.setSize(
        IOPathResolver::maximumDeviceChannels,
        bufferSize.load(),
        false,
        true,
        false
    );

    mixScratch.setSize(
        juce::jmax(1, outputChannels),
        bufferSize.load(),
        false,
        true,
        false
    );

    if (mixer != nullptr)
    {
        mixer->prepareToPlay(
            sampleRate.load(),
            bufferSize.load(),
            juce::jmax(1, outputChannels)
        );
    }

    // Core Integration: prepare the integrated path with the
    // device's real settings and size its scratch buffers.
    if (professionalMixer != nullptr)
    {
        professionalMixer->prepare(
            sampleRate.load(),
            bufferSize.load(),
            juce::jmax(1, outputChannels)
        );
    }

    if (midiIntegration != nullptr)
    {
        midiIntegration->prepare(
            sampleRate.load(),
            bufferSize.load()
        );
    }

    trackScratch.setSize(
        juce::jmax(1, outputChannels),
        bufferSize.load(),
        false,
        true,
        false
    );

    midiScratch.setSize(
        juce::jmax(1, outputChannels),
        bufferSize.load(),
        false,
        true,
        false
    );

    // Prepare the unified graph with the device's real settings
    // so the callback's final stage is ready before the first
    // sounding block.
    audioGraph.prepare(
        sampleRate.load(),
        bufferSize.load(),
        juce::jmax(1, outputChannels)
    );

    DBG("Fusion DAW audio device started.");
}

//==============================================================
// Device stopped
//==============================================================

void AudioEngine::audioDeviceStopped()
{
    playing.store(false);
    recording.store(false);

    audioGraph.setPlaying(false);
    audioGraph.release();
}

//==============================================================
// Transport
//==============================================================

void AudioEngine::startPlayback()
{
    playing.store(true);
    audioGraph.setPlaying(true);

    // The transport state follows the engine (its position is
    // advanced by the callback while engine clock drive is on),
    // and the MIDI scheduler only emits while it is playing.
    if (transport != nullptr)
        transport->play();

    if (midiIntegration != nullptr)
        midiIntegration->startPlayback();
}

void AudioEngine::stopPlayback()
{
    playing.store(false);
    audioGraph.setPlaying(false);

    if (midiIntegration != nullptr)
        midiIntegration->stopPlayback();

    if (transport != nullptr)
        transport->stop();
}

void AudioEngine::startRecording()
{
    recording.store(true);
}

void AudioEngine::stopRecording()
{
    recording.store(false);
}

//==============================================================
// Status
//==============================================================

bool AudioEngine::isPlaying() const
{
    return playing.load();
}

bool AudioEngine::isRecording() const
{
    return recording.load();
}

//==============================================================
// Device information
//==============================================================

double AudioEngine::getSampleRate() const
{
    return sampleRate.load();
}

int AudioEngine::getBufferSize() const
{
    return bufferSize.load();
}

//==============================================================
// Peak meters
//==============================================================

float AudioEngine::getInputPeak(int channel) const
{
    if (channel < 0 || channel >= maximumMeterChannels)
        return 0.0f;

    return inputPeaks[channel].load();
}

float AudioEngine::getOutputPeak(int channel) const
{
    if (channel < 0 || channel >= maximumMeterChannels)
        return 0.0f;

    return outputPeaks[channel].load();
}

bool AudioEngine::isInputClipping(int channel) const
{
    if (channel < 0 || channel >= maximumMeterChannels)
        return false;

    return inputClipping[channel].load();
}

void AudioEngine::resetInputClipping(int channel)
{
    if (channel >= 0 && channel < maximumMeterChannels)
    {
        inputClipping[channel].store(false);
    }
}

void AudioEngine::resetAllInputClipping()
{
    for (int channel = 0; channel < maximumMeterChannels; ++channel)
    {
        inputClipping[channel].store(false);
    }
}

//==============================================================
// Device manager
//==============================================================

juce::AudioDeviceManager& AudioEngine::getDeviceManager()
{
    return deviceManager;
}

//==============================================================
// Unified audio graph (Step 56)
//==============================================================

FusionAudioGraph& AudioEngine::getAudioGraph()
{
    return audioGraph;
}
