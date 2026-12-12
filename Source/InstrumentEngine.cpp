#include "InstrumentEngine.h"

InstrumentEngine::InstrumentEngine()
{
    juce::addDefaultFormatsToManager(formatManager);
}

InstrumentEngine::~InstrumentEngine()
{
    unloadInstrument();
}

void InstrumentEngine::initialize(
    double sampleRate,
    int maximumBlockSize)
{
    if (sampleRate <= 0.0 || maximumBlockSize <= 0)
        return;

    currentSampleRate = sampleRate;
    currentBlockSize = maximumBlockSize;
}

bool InstrumentEngine::loadInstrument(
    const juce::PluginDescription& description)
{
    lastError.clear();

    if (description.pluginFormatName.isEmpty())
    {
        lastError = "Invalid plugin format.";
        return false;
    }

    // Stop audio playback before loading or replacing an instrument.
    unloadInstrument();

    auto newInstrument =
        formatManager.createPluginInstance(
            description,
            currentSampleRate,
            currentBlockSize,
            lastError
        );

    if (newInstrument == nullptr)
    {
        if (lastError.isEmpty())
            lastError = "The instrument could not be loaded.";

        return false;
    }

    if (newInstrument->getPluginDescription().isInstrument == false)
    {
        lastError = "The selected plugin is not an instrument.";
        newInstrument.reset();
        return false;
    }

    newInstrument->setRateAndBufferSizeDetails(
        currentSampleRate,
        currentBlockSize
    );

    newInstrument->prepareToPlay(
        currentSampleRate,
        currentBlockSize
    );

    instrument = std::move(newInstrument);

    enabled.store(true);

    return true;
}

void InstrumentEngine::unloadInstrument()
{
    if (instrument != nullptr)
    {
        instrument->releaseResources();
        instrument.reset();
    }
}

bool InstrumentEngine::isInstrumentLoaded() const
{
    return instrument != nullptr;
}

juce::String InstrumentEngine::getInstrumentName() const
{
    if (instrument == nullptr)
        return "No Instrument Loaded";

    return instrument->getName();
}

juce::String InstrumentEngine::getLastError() const
{
    return lastError;
}

void InstrumentEngine::prepareToPlay(
    double sampleRate,
    int maximumBlockSize)
{
    if (sampleRate <= 0.0 || maximumBlockSize <= 0)
        return;

    currentSampleRate = sampleRate;
    currentBlockSize = maximumBlockSize;

    if (instrument != nullptr)
    {
        instrument->releaseResources();

        instrument->setRateAndBufferSizeDetails(
            currentSampleRate,
            currentBlockSize
        );

        instrument->prepareToPlay(
            currentSampleRate,
            currentBlockSize
        );
    }
}

void InstrumentEngine::processBlock(
    juce::AudioBuffer<float>& audioBuffer,
    juce::MidiBuffer& midiBuffer)
{
    if (!enabled.load() || instrument == nullptr)
    {
        audioBuffer.clear();
        return;
    }

    instrument->processBlock(
        audioBuffer,
        midiBuffer
    );
}

void InstrumentEngine::allNotesOff()
{
    juce::MidiBuffer midiBuffer;

    for (int channel = 1; channel <= 16; ++channel)
    {
        midiBuffer.addEvent(
            juce::MidiMessage::allNotesOff(channel),
            0
        );
    }

    if (instrument != nullptr)
    {
        juce::AudioBuffer<float> silence(
            juce::jmax(
                1,
                instrument->getTotalNumOutputChannels()
            ),
            currentBlockSize
        );

        silence.clear();

        instrument->processBlock(
            silence,
            midiBuffer
        );
    }
}

void InstrumentEngine::setInstrumentEnabled(bool shouldEnable)
{
    enabled.store(shouldEnable);
}

bool InstrumentEngine::isInstrumentEnabled() const
{
    return enabled.load();
}

juce::AudioPluginFormatManager&
InstrumentEngine::getFormatManager()
{
    return formatManager;
}

juce::KnownPluginList&
InstrumentEngine::getKnownPluginList()
{
    return knownPlugins;
}
