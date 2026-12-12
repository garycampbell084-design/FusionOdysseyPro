#include "AudioEngine.h"

AudioEngine::AudioEngine()
{
}

AudioEngine::~AudioEngine()
{
    shutdown();
}

// Initialize the audio system
bool AudioEngine::initialize()
{
    shutdown();

    auto result = deviceManager.initialise(
        2,                  // Stereo input
        2,                  // Stereo output
        nullptr,
        true                // Select default device if necessary
    );

    if (result.isNotEmpty())
    {
        juce::Logger::writeToLog(
            "Fusion DAW Audio Initialization Error: " + result
        );

        return false;
    }

    deviceManager.addAudioCallback(this);

    if (auto* device = deviceManager.getCurrentAudioDevice())
    {
        sampleRate.store(device->getCurrentSampleRate());
        bufferSize.store(device->getCurrentBufferSizeSamples());
    }

    juce::Logger::writeToLog(
        "Fusion DAW Audio Engine Initialized"
    );

    return true;
}

// Shut down audio system
void AudioEngine::shutdown()
{
    playing.store(false);
    recording.store(false);

    deviceManager.removeAudioCallback(this);
    deviceManager.closeAudioDevice();
}

// Main audio processing callback
void AudioEngine::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& context)
{
    juce::ignoreUnused(context);
    juce::ScopedNoDenormals noDenormals;

    // Clear output buffers until the track playback engine is connected.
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

    // Audio input is available for future recording and monitoring.
    juce::ignoreUnused(inputChannelData);
    juce::ignoreUnused(numInputChannels);
}

// Audio device starts
void AudioEngine::audioDeviceAboutToStart(
    juce::AudioIODevice* device)
{
    if (device == nullptr)
        return;

    sampleRate.store(device->getCurrentSampleRate());
    bufferSize.store(device->getCurrentBufferSizeSamples());

    juce::Logger::writeToLog(
        "Audio Device Started: " + device->getName()
    );
}

// Audio device stops
void AudioEngine::audioDeviceStopped()
{
    juce::Logger::writeToLog(
        "Fusion DAW Audio Device Stopped"
    );
}

// Playback controls
void AudioEngine::startPlayback()
{
    playing.store(true);
}

void AudioEngine::stopPlayback()
{
    playing.store(false);
}

// Recording controls
void AudioEngine::startRecording()
{
    recording.store(true);
}

void AudioEngine::stopRecording()
{
    recording.store(false);
}

// Playback status
bool AudioEngine::isPlaying() const
{
    return playing.load();
}

// Recording status
bool AudioEngine::isRecording() const
{
    return recording.load();
}

// Audio configuration
double AudioEngine::getSampleRate() const
{
    return sampleRate.load();
}

int AudioEngine::getBufferSize() const
{
    return bufferSize.load();
}

// Access audio device manager
juce::AudioDeviceManager& AudioEngine::getDeviceManager()
{
    return deviceManager;
}
