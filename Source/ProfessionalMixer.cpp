#include "ProfessionalMixer.h"

ProfessionalMixer::ProfessionalMixer()
{
    for (auto& chain : insertChains)
        chain = std::make_unique<EffectsEngine>();

    for (auto& channelSends : sendLevels)
        for (auto& level : channelSends)
            level.store(0.0f);
}

ProfessionalMixer::~ProfessionalMixer()
{
    releaseResources();
}

bool ProfessionalMixer::prepare(
    double sampleRate,
    int maximumExpectedBlockSize,
    int numberOfChannels)
{
    if (sampleRate <= 0.0 ||
        maximumExpectedBlockSize <= 0 ||
        numberOfChannels < 1 ||
        numberOfChannels > 2)
    {
        lastError = "Invalid ProfessionalMixer prepare parameters.";
        return false;
    }

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = numberOfChannels;

    if (!mixerEngine.prepare(
            sampleRate,
            maximumBlockSize,
            numberOfChannels))
    {
        lastError = "MixerEngine failed to prepare.";
        return false;
    }

    routingEngine.prepare(numberOfChannels, maximumBlockSize);

    for (auto& chain : insertChains)
    {
        chain->prepareToPlay(
            sampleRate,
            maximumBlockSize,
            numberOfChannels
        );
    }

    sendScratch.setSize(channelCount, maximumBlockSize);
    returnsBuffer.setSize(channelCount, maximumBlockSize);

    lastError.clear();
    return true;
}

void ProfessionalMixer::releaseResources()
{
    for (auto& chain : insertChains)
        chain->releaseResources();
}

//==============================================================================
// Channel controls
//==============================================================================

bool ProfessionalMixer::isValidChannel(int channel) const
{
    return channel >= 0 && channel < maximumChannels;
}

void ProfessionalMixer::setChannelVolume(int channel, float volume)
{
    if (isValidChannel(channel))
        mixerEngine.setTrackVolume(channel, volume);
}

float ProfessionalMixer::getChannelVolume(int channel) const
{
    return isValidChannel(channel)
        ? mixerEngine.getTrackVolume(channel)
        : 0.0f;
}

void ProfessionalMixer::setChannelPan(int channel, float pan)
{
    if (isValidChannel(channel))
        mixerEngine.setTrackPan(channel, pan);
}

float ProfessionalMixer::getChannelPan(int channel) const
{
    return isValidChannel(channel)
        ? mixerEngine.getTrackPan(channel)
        : 0.0f;
}

void ProfessionalMixer::setChannelMuted(int channel, bool muted)
{
    if (isValidChannel(channel))
        mixerEngine.setTrackMuted(channel, muted);
}

bool ProfessionalMixer::isChannelMuted(int channel) const
{
    return isValidChannel(channel) &&
           mixerEngine.isTrackMuted(channel);
}

void ProfessionalMixer::setChannelSolo(int channel, bool solo)
{
    if (isValidChannel(channel))
        mixerEngine.setTrackSolo(channel, solo);
}

bool ProfessionalMixer::isChannelSolo(int channel) const
{
    return isValidChannel(channel) &&
           mixerEngine.isTrackSolo(channel);
}

//==============================================================================
// Insert chain
//==============================================================================

bool ProfessionalMixer::addChannelPlugin(
    int channel,
    std::unique_ptr<juce::AudioProcessor> processor,
    const juce::String& name)
{
    if (!isValidChannel(channel))
    {
        lastError = "Invalid mixer channel.";
        return false;
    }

    if (!insertChains[channel]->addProcessor(
            std::move(processor), name))
    {
        lastError = insertChains[channel]->getLastError();
        return false;
    }

    lastError.clear();
    return true;
}

bool ProfessionalMixer::addChannelPlugin(
    int channel,
    std::unique_ptr<juce::AudioProcessor> processor,
    const juce::String& name,
    const juce::PluginDescription& description)
{
    if (!isValidChannel(channel))
    {
        lastError = "Invalid mixer channel.";
        return false;
    }

    if (!insertChains[channel]->addProcessor(
            std::move(processor), name, description))
    {
        lastError = insertChains[channel]->getLastError();
        return false;
    }

    lastError.clear();
    return true;
}

void ProfessionalMixer::clearChannelEffects(int channel)
{
    if (isValidChannel(channel))
        insertChains[channel]->clearEffects();
}

void ProfessionalMixer::setChannelEffectEnabled(
    int channel,
    const juce::String& effectId,
    bool enabled)
{
    if (isValidChannel(channel))
        insertChains[channel]->setEffectEnabled(effectId, enabled);
}

bool ProfessionalMixer::getChannelEffectState(
    int channel,
    const juce::String& effectId,
    juce::MemoryBlock& state) const
{
    if (!isValidChannel(channel))
        return false;

    return insertChains[channel]->getEffectState(effectId, state);
}

MixerEngine& ProfessionalMixer::getMixerEngine()
{
    return mixerEngine;
}

const MixerEngine& ProfessionalMixer::getMixerEngine() const
{
    return mixerEngine;
}

bool ProfessionalMixer::addChannelEffect(
    int channel,
    EffectsEngine::EffectType type,
    const juce::String& name)
{
    if (!isValidChannel(channel))
    {
        lastError = "Invalid mixer channel.";
        return false;
    }

    if (!insertChains[channel]->addEffect(type, name))
    {
        lastError = insertChains[channel]->getLastError();
        return false;
    }

    lastError.clear();
    return true;
}

bool ProfessionalMixer::removeChannelEffect(
    int channel,
    const juce::String& effectId)
{
    if (!isValidChannel(channel))
    {
        lastError = "Invalid mixer channel.";
        return false;
    }

    if (!insertChains[channel]->removeEffect(effectId))
    {
        lastError = insertChains[channel]->getLastError();
        return false;
    }

    lastError.clear();
    return true;
}

void ProfessionalMixer::setChannelEffectBypassed(
    int channel,
    const juce::String& effectId,
    bool bypassed)
{
    if (isValidChannel(channel))
        insertChains[channel]->setEffectBypassed(effectId, bypassed);
}

std::vector<EffectsEngine::EffectInfo>
ProfessionalMixer::getChannelEffects(int channel) const
{
    if (!isValidChannel(channel))
        return {};

    return insertChains[channel]->getEffects();
}

int ProfessionalMixer::getChannelEffectCount(int channel) const
{
    if (!isValidChannel(channel))
        return 0;

    return insertChains[channel]->getNumberOfEffects();
}

//==============================================================================
// Sends and bus returns
//==============================================================================

void ProfessionalMixer::setSendLevel(
    int channel,
    int bus,
    float level)
{
    if (!isValidChannel(channel) ||
        bus < 0 || bus >= maximumSendBuses)
        return;

    sendLevels[channel][bus].store(
        juce::jlimit(0.0f, 2.0f, level)
    );
}

float ProfessionalMixer::getSendLevel(
    int channel,
    int bus) const
{
    if (!isValidChannel(channel) ||
        bus < 0 || bus >= maximumSendBuses)
        return 0.0f;

    return sendLevels[channel][bus].load();
}

void ProfessionalMixer::setBusVolume(int bus, float volume)
{
    routingEngine.setBusGain(bus, volume);
}

void ProfessionalMixer::setBusMuted(int bus, bool muted)
{
    routingEngine.setBusMuted(bus, muted);
}

//==============================================================================
// Master section
//==============================================================================

void ProfessionalMixer::setMasterVolume(float volume)
{
    mixerEngine.setMasterVolume(volume);
}

float ProfessionalMixer::getMasterVolume() const
{
    return mixerEngine.getMasterVolume();
}

float ProfessionalMixer::getMasterPeak() const
{
    return mixerEngine.getMasterPeak();
}

//==============================================================================
// Processing
//==============================================================================

void ProfessionalMixer::beginBlock(int numberOfSamples)
{
    mixerEngine.beginBlock(numberOfSamples);
    routingEngine.beginBlock();
}

void ProfessionalMixer::processChannel(
    int channel,
    juce::AudioBuffer<float>& channelAudio,
    int numberOfSamples)
{
    if (!isValidChannel(channel))
        return;

    const int samples = juce::jmin(
        numberOfSamples,
        juce::jmin(
            maximumBlockSize,
            channelAudio.getNumSamples()
        )
    );

    if (samples <= 0)
        return;

    // 1. Insert chain, in place.
    insertChains[channel]->processBlock(channelAudio, emptyMidi);

    // 2. Gain / pan / mute / solo summing into the mix.
    mixerEngine.processTrack(channel, channelAudio, samples);

    // 3. Post-fader sends into the routing buses. The routing engine's
    //    addToBus has no gain parameter, so the send level is applied
    //    to a scratch copy of the processed channel audio.
    const int channels = juce::jmin(
        channelCount,
        channelAudio.getNumChannels()
    );

    for (int bus = 0; bus < maximumSendBuses; ++bus)
    {
        const float level = sendLevels[channel][bus].load();

        if (level <= 0.0f)
            continue;

        for (int ch = 0; ch < channels; ++ch)
            sendScratch.copyFrom(ch, 0, channelAudio, ch, 0, samples);

        sendScratch.applyGain(0, samples, level);

        routingEngine.addToBus(bus, sendScratch);
    }
}

void ProfessionalMixer::finishBlock(
    juce::AudioBuffer<float>& output,
    int numberOfSamples)
{
    const int samples = juce::jmin(
        numberOfSamples,
        juce::jmin(
            maximumBlockSize,
            output.getNumSamples()
        )
    );

    if (samples <= 0)
        return;

    // MixerEngine writes the master (it clears the range it writes).
    mixerEngine.finishBlock(output, samples);

    // AudioRoutingEngine::finishBlock clears its destination first,
    // so the bus returns are summed into a scratch buffer and then
    // added on top of the master.
    returnsBuffer.clear();

    routingEngine.finishBlock(returnsBuffer);

    const int channels = juce::jmin(
        channelCount,
        output.getNumChannels()
    );

    for (int ch = 0; ch < channels; ++ch)
        output.addFrom(ch, 0, returnsBuffer, ch, 0, samples);
}

juce::String ProfessionalMixer::getLastError() const
{
    return lastError;
}
