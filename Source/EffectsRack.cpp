#include "EffectsRack.h"

EffectsRack::EffectsRack()
{
    for (auto& flag : slotEnabled)
        flag.store(true);
}

EffectsRack::~EffectsRack() = default;

bool EffectsRack::prepare(
    double sampleRate, int maximumBlockSize, int channels)
{
    if (sampleRate <= 0.0 || maximumBlockSize <= 0 ||
        channels < 1 || channels > 2)
        return false;

    bool ok = gate.prepare(sampleRate, maximumBlockSize, channels);
    ok = saturation.prepare(
        sampleRate, maximumBlockSize, channels) && ok;
    ok = modulation.prepare(
        sampleRate, maximumBlockSize, channels) && ok;
    ok = limiter.prepare(
        sampleRate, maximumBlockSize, channels) && ok;

    insertChain.prepareToPlay(
        sampleRate, maximumBlockSize, channels);

    return ok;
}

void EffectsRack::releaseResources()
{
    insertChain.releaseResources();
    gate.reset();
    saturation.reset();
    modulation.reset();
    limiter.reset();
}

void EffectsRack::setSlotEnabled(Slot slot, bool enabled)
{
    const int index = static_cast<int>(slot);

    if (index >= 0 && index < static_cast<int>(Slot::NumSlots))
        slotEnabled[index].store(enabled);
}

bool EffectsRack::isSlotEnabled(Slot slot) const
{
    const int index = static_cast<int>(slot);

    if (index < 0 || index >= static_cast<int>(Slot::NumSlots))
        return false;

    return slotEnabled[index].load();
}

GateEngine& EffectsRack::getGate()
{
    return gate;
}

SaturationEngine& EffectsRack::getSaturation()
{
    return saturation;
}

EffectsEngine& EffectsRack::getInsertChain()
{
    return insertChain;
}

ModulationEngine& EffectsRack::getModulation()
{
    return modulation;
}

LimiterEngine& EffectsRack::getLimiter()
{
    return limiter;
}

void EffectsRack::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    if (buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    if (isSlotEnabled(Slot::Gate))
        gate.processBlock(buffer);

    if (isSlotEnabled(Slot::Saturation))
        saturation.processBlock(buffer);

    if (isSlotEnabled(Slot::InsertChain))
        insertChain.processBlock(buffer, midiMessages);

    if (isSlotEnabled(Slot::Modulation))
        modulation.processBlock(buffer);

    if (isSlotEnabled(Slot::Limiter))
        limiter.processBlock(buffer);
}
