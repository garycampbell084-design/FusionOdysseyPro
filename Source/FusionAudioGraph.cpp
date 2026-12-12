#include "FusionAudioGraph.h"

FusionAudioGraph::FusionAudioGraph()
{
}

FusionAudioGraph::~FusionAudioGraph()
{
    release();
}

void FusionAudioGraph::prepare(
    double sampleRate,
    int maximumBlockSize,
    int outputChannels)
{
    jassert(sampleRate > 0.0);
    jassert(maximumBlockSize > 0);
    jassert(outputChannels > 0);

    if (sampleRate <= 0.0 ||
        maximumBlockSize <= 0 ||
        outputChannels <= 0)
        return;

    currentSampleRate = sampleRate;
    currentBlockSize = maximumBlockSize;
    currentOutputChannels = outputChannels;

    auto currentProcessor = std::atomic_load(&processor);

    if (currentProcessor != nullptr)
    {
        currentProcessor->setPlayConfigDetails(
            currentOutputChannels,
            currentOutputChannels,
            currentSampleRate,
            currentBlockSize
        );

        currentProcessor->prepareToPlay(
            currentSampleRate,
            currentBlockSize
        );
    }

    prepared.store(true);
}

void FusionAudioGraph::release()
{
    playing.store(false);

    auto currentProcessor = std::atomic_load(&processor);

    if (currentProcessor != nullptr)
        currentProcessor->releaseResources();

    prepared.store(false);

    inputPeak.store(0.0f);
    outputPeak.store(0.0f);
}

void FusionAudioGraph::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    if (!prepared.load())
    {
        buffer.clear();
        midiMessages.clear();
        return;
    }

    if (!playing.load())
    {
        buffer.clear();
        midiMessages.clear();
        inputPeak.store(0.0f);
        outputPeak.store(0.0f);
        return;
    }

    updateMeters(buffer);

    if (!midiEnabled.load())
        midiMessages.clear();

    // Load the installed processor once for this block. An install
    // on another thread publishes a new shared_ptr atomically, so
    // this block always sees one whole processor or none - and the
    // processor stays alive until this block is done with it.
    auto currentProcessor = std::atomic_load(&processor);

    if (currentProcessor != nullptr)
    {
        currentProcessor->processBlock(
            buffer,
            midiMessages
        );
    }

    const float volume = masterVolume.load();

    if (masterMuted.load())
    {
        buffer.clear();
    }
    else
    {
        buffer.applyGain(volume);
    }

    float peak = 0.0f;

    for (int channel = 0;
         channel < buffer.getNumChannels();
         ++channel)
    {
        peak = juce::jmax(
            peak,
            buffer.getMagnitude(
                channel,
                0,
                buffer.getNumSamples()
            )
        );
    }

    outputPeak.store(peak);
}

void FusionAudioGraph::setPlaying(bool shouldPlay)
{
    playing.store(shouldPlay);
}

bool FusionAudioGraph::isPlaying() const
{
    return playing.load();
}

void FusionAudioGraph::setMasterVolume(float volume)
{
    masterVolume.store(
        juce::jlimit(0.0f, 2.0f, volume)
    );
}

float FusionAudioGraph::getMasterVolume() const
{
    return masterVolume.load();
}

void FusionAudioGraph::setMasterMuted(bool shouldMute)
{
    masterMuted.store(shouldMute);
}

bool FusionAudioGraph::isMasterMuted() const
{
    return masterMuted.load();
}

float FusionAudioGraph::getInputPeak() const
{
    return inputPeak.load();
}

float FusionAudioGraph::getOutputPeak() const
{
    return outputPeak.load();
}

void FusionAudioGraph::setMidiEnabled(bool enabled)
{
    midiEnabled.store(enabled);
}

bool FusionAudioGraph::isMidiEnabled() const
{
    return midiEnabled.load();
}

bool FusionAudioGraph::isPrepared() const
{
    return prepared.load();
}

double FusionAudioGraph::getSampleRate() const
{
    return currentSampleRate;
}

bool FusionAudioGraph::setProcessor(
    std::unique_ptr<juce::AudioProcessor> newProcessor)
{
    // The one refusal: never swap the sounding processor
    // mid-stream. Stop the transport first (see header contract).
    if (playing.load())
        return false;

    std::shared_ptr<juce::AudioProcessor> published(
        std::move(newProcessor)
    );

    // Install-while-prepared: prepare the new processor with the
    // graph's current settings BEFORE publishing it, so it is
    // ready the moment the audio thread picks it up. When the
    // graph is unprepared, prepare() will prepare it later.
    if (published != nullptr && prepared.load())
    {
        published->setPlayConfigDetails(
            currentOutputChannels,
            currentOutputChannels,
            currentSampleRate,
            currentBlockSize
        );

        published->prepareToPlay(
            currentSampleRate,
            currentBlockSize
        );
    }

    // Atomic publication: the audio thread loads this pointer once
    // per block and never locks. The replaced processor is released
    // when the last in-flight block's reference drops.
    std::atomic_store(&processor, published);

    return true;
}

std::shared_ptr<juce::AudioProcessor>
FusionAudioGraph::getProcessor() const
{
    return std::atomic_load(&processor);
}

void FusionAudioGraph::updateMeters(
    const juce::AudioBuffer<float>& buffer)
{
    float peak = 0.0f;

    for (int channel = 0;
         channel < buffer.getNumChannels();
         ++channel)
    {
        peak = juce::jmax(
            peak,
            buffer.getMagnitude(
                channel,
                0,
                buffer.getNumSamples()
            )
        );
    }

    inputPeak.store(peak);
}
