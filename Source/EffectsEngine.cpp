#include "EffectsEngine.h"

#include <cmath>

namespace
{
    class BuiltInEffectProcessor : public juce::AudioProcessor
    {
    public:
        explicit BuiltInEffectProcessor(
            EffectsEngine::EffectType effectType)
            : juce::AudioProcessor(
                BusesProperties()
                    .withInput("Input", juce::AudioChannelSet::stereo(), true)
                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
              type(effectType)
        {
        }

        const juce::String getName() const override
        {
            switch (type)
            {
                case EffectsEngine::EffectType::Equalizer:
                    return "Fusion Parametric EQ";

                case EffectsEngine::EffectType::Compressor:
                    return "Fusion Compressor";

                case EffectsEngine::EffectType::Reverb:
                    return "Fusion Reverb";

                case EffectsEngine::EffectType::Delay:
                    return "Fusion Delay";

                case EffectsEngine::EffectType::HighPassFilter:
                    return "Fusion High Pass";

                case EffectsEngine::EffectType::LowPassFilter:
                    return "Fusion Low Pass";

                default:
                    return "Fusion Effect";
            }
        }

        void prepareToPlay(
            double sampleRate,
            int maximumExpectedSamplesPerBlock) override
        {
            juce::dsp::ProcessSpec spec;
            spec.sampleRate = sampleRate;
            spec.maximumBlockSize =
                static_cast<juce::uint32>(maximumExpectedSamplesPerBlock);
            spec.numChannels = 2;

            filter.reset();
            compressor.reset();
            reverb.reset();
            delay.reset();

            if (type == EffectsEngine::EffectType::Equalizer)
            {
                *filter.state =
                    *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                        sampleRate,
                        1000.0,
                        0.8,
                        juce::Decibels::decibelsToGain(3.0f)
                    );
            }
            else if (type == EffectsEngine::EffectType::HighPassFilter)
            {
                *filter.state =
                    *juce::dsp::IIR::Coefficients<float>::makeHighPass(
                        sampleRate,
                        80.0,
                        0.707
                    );
            }
            else if (type == EffectsEngine::EffectType::LowPassFilter)
            {
                *filter.state =
                    *juce::dsp::IIR::Coefficients<float>::makeLowPass(
                        sampleRate,
                        12000.0,
                        0.707
                    );
            }

            compressor.setThreshold(-18.0f);
            compressor.setRatio(3.0f);
            compressor.setAttack(10.0f);
            compressor.setRelease(100.0f);

            juce::dsp::Reverb::Parameters reverbParameters;
            reverbParameters.roomSize = 0.5f;
            reverbParameters.damping = 0.5f;
            reverbParameters.wetLevel = 0.25f;
            reverbParameters.dryLevel = 0.75f;
            reverbParameters.width = 1.0f;

            reverb.setParameters(reverbParameters);

            delay.prepare(spec);
            delay.setMaximumDelayInSamples(
                static_cast<int>(sampleRate * 2.0)
            );

            delay.setDelay(static_cast<float>(sampleRate * 0.35));

            filter.prepare(spec);
            compressor.prepare(spec);
            reverb.prepare(spec);
        }

        void releaseResources() override
        {
            filter.reset();
            compressor.reset();
            reverb.reset();
            delay.reset();
        }

        void processBlock(
            juce::AudioBuffer<float>& buffer,
            juce::MidiBuffer& midiMessages) override
        {
            juce::ignoreUnused(midiMessages);

            juce::ScopedNoDenormals noDenormals;

            const int channels = buffer.getNumChannels();

            if (channels == 0)
                return;

            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> context(block);

            switch (type)
            {
                case EffectsEngine::EffectType::Equalizer:
                case EffectsEngine::EffectType::HighPassFilter:
                case EffectsEngine::EffectType::LowPassFilter:
                    filter.process(context);
                    break;

                case EffectsEngine::EffectType::Compressor:
                    compressor.process(context);
                    break;

                case EffectsEngine::EffectType::Reverb:
                    reverb.process(context);
                    break;

                case EffectsEngine::EffectType::Delay:
                    processDelay(buffer);
                    break;

                default:
                    break;
            }
        }

        bool hasEditor() const override
        {
            return false;
        }

        juce::AudioProcessorEditor* createEditor() override
        {
            return nullptr;
        }

        bool acceptsMidi() const override
        {
            return false;
        }

        bool producesMidi() const override
        {
            return false;
        }

        bool isMidiEffect() const override
        {
            return false;
        }

        double getTailLengthSeconds() const override
        {
            if (type == EffectsEngine::EffectType::Reverb)
                return 5.0;

            if (type == EffectsEngine::EffectType::Delay)
                return 3.0;

            return 0.0;
        }

        int getNumPrograms() override
        {
            return 1;
        }

        int getCurrentProgram() override
        {
            return 0;
        }

        void setCurrentProgram(int) override {}

        const juce::String getProgramName(int) override
        {
            return "Default";
        }

        void changeProgramName(int, const juce::String&) override {}

        void getStateInformation(
            juce::MemoryBlock& destination) override
        {
            destination.reset();
        }

        void setStateInformation(
            const void*, int) override
        {
        }

        bool isBusesLayoutSupported(
            const BusesLayout& layouts) const override
        {
            const auto input = layouts.getMainInputChannelSet();
            const auto output = layouts.getMainOutputChannelSet();

            return input == output &&
                   (output == juce::AudioChannelSet::mono() ||
                    output == juce::AudioChannelSet::stereo());
        }

    private:
        EffectsEngine::EffectType type;

        juce::dsp::ProcessorDuplicator<
            juce::dsp::IIR::Filter<float>,
            juce::dsp::IIR::Coefficients<float>> filter;

        juce::dsp::Compressor<float> compressor;

        juce::dsp::Reverb reverb;

        juce::dsp::DelayLine<
            float,
            juce::dsp::DelayLineInterpolationTypes::Linear> delay { 192000 };

        void processDelay(juce::AudioBuffer<float>& buffer)
        {
            const int channels = buffer.getNumChannels();
            const int samples = buffer.getNumSamples();

            for (int channel = 0; channel < channels; ++channel)
            {
                float* data = buffer.getWritePointer(channel);

                for (int sample = 0; sample < samples; ++sample)
                {
                    const float input = data[sample];

                    const float delayed =
                        delay.popSample(channel);

                    delay.pushSample(
                        channel,
                        input + delayed * 0.35f
                    );

                    data[sample] =
                        input * 0.7f + delayed * 0.3f;
                }
            }
        }
    };
}

EffectsEngine::EffectsEngine()
{
    chainSnapshot = std::make_shared<ChainSnapshot>();
}

EffectsEngine::~EffectsEngine()
{
    releaseResources();
}

std::shared_ptr<const EffectsEngine::ChainSnapshot>
EffectsEngine::loadSnapshot() const
{
    return std::atomic_load(&chainSnapshot);
}

void EffectsEngine::publishEditedChain(
    std::vector<std::shared_ptr<EffectSlot>> slots)
{
    auto snapshot = std::make_shared<ChainSnapshot>();
    snapshot->slots = std::move(slots);

    std::atomic_store(
        &chainSnapshot,
        std::shared_ptr<const ChainSnapshot>(std::move(snapshot)));
}

void EffectsEngine::prepareToPlay(
    double sampleRate,
    int maximumExpectedBlockSize,
    int numberOfChannels)
{
    const juce::ScopedLock lock(editLock);

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = numberOfChannels;

    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return;

    for (auto& slot : snapshot->slots)
    {
        if (slot != nullptr && slot->processor != nullptr)
        {
            slot->processor->setPlayConfigDetails(
                channelCount,
                channelCount,
                currentSampleRate,
                maximumBlockSize
            );

            slot->processor->prepareToPlay(
                currentSampleRate,
                maximumBlockSize
            );
        }
    }
}

void EffectsEngine::releaseResources()
{
    const juce::ScopedLock lock(editLock);

    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return;

    for (auto& slot : snapshot->slots)
    {
        if (slot != nullptr && slot->processor != nullptr)
            slot->processor->releaseResources();
    }
}

bool EffectsEngine::addEffect(
    EffectType type,
    const juce::String& name)
{
    const juce::ScopedLock lock(editLock);

    auto processor = createEffect(type);

    if (processor == nullptr)
    {
        lastError = "Could not create this effect.";
        return false;
    }

    processor->setPlayConfigDetails(
        channelCount,
        channelCount,
        currentSampleRate,
        maximumBlockSize
    );

    processor->prepareToPlay(
        currentSampleRate,
        maximumBlockSize
    );

    auto slot = std::make_shared<EffectSlot>();

    slot->info.id = juce::Uuid().toString();
    slot->info.name = name.isNotEmpty()
        ? name
        : processor->getName();

    slot->info.type = type;
    slot->info.enabled = true;
    slot->info.bypassed = false;
    slot->enabled.store(true);
    slot->bypassed.store(false);

    slot->processor = std::move(processor);

    // Copy-on-write: build the new chain from the current
    // snapshot and publish it whole. Blocks in flight keep the
    // snapshot they started with.
    auto slots = loadSnapshot() != nullptr
        ? loadSnapshot()->slots
        : std::vector<std::shared_ptr<EffectSlot>>{};

    slots.push_back(std::move(slot));

    publishEditedChain(std::move(slots));

    lastError.clear();

    return true;
}

bool EffectsEngine::addProcessor(
    std::unique_ptr<juce::AudioProcessor> processor,
    const juce::String& name)
{
    return addProcessor(std::move(processor), name, std::nullopt);
}

bool EffectsEngine::addProcessor(
    std::unique_ptr<juce::AudioProcessor> processor,
    const juce::String& name,
    const std::optional<juce::PluginDescription>& description)
{
    const juce::ScopedLock lock(editLock);

    if (processor == nullptr)
    {
        lastError = "No processor to load.";
        return false;
    }

    processor->setPlayConfigDetails(
        channelCount,
        channelCount,
        currentSampleRate,
        maximumBlockSize
    );

    processor->prepareToPlay(
        currentSampleRate,
        maximumBlockSize
    );

    auto slot = std::make_shared<EffectSlot>();

    slot->info.id = juce::Uuid().toString();
    slot->info.name = name.isNotEmpty()
        ? name
        : processor->getName();

    slot->info.type = EffectType::ThirdPartyPlugin;
    slot->info.enabled = true;
    slot->info.bypassed = false;
    slot->enabled.store(true);
    slot->bypassed.store(false);

    if (description.has_value())
    {
        slot->pluginDescription = *description;
        slot->hasPluginDescription = true;
    }

    slot->processor = std::move(processor);

    // Same copy-on-write publication as addEffect().
    auto slots = loadSnapshot() != nullptr
        ? loadSnapshot()->slots
        : std::vector<std::shared_ptr<EffectSlot>>{};

    slots.push_back(std::move(slot));

    publishEditedChain(std::move(slots));

    lastError.clear();

    return true;
}

bool EffectsEngine::removeEffect(
    const juce::String& effectId)
{
    const juce::ScopedLock lock(editLock);

    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
    {
        lastError = "Effect not found.";
        return false;
    }

    std::vector<std::shared_ptr<EffectSlot>> slots;
    slots.reserve(snapshot->slots.size());

    bool found = false;

    for (auto& slot : snapshot->slots)
    {
        if (slot != nullptr && slot->info.id == effectId)
        {
            found = true;
            continue;
        }

        slots.push_back(slot);
    }

    if (!found)
    {
        lastError = "Effect not found.";
        return false;
    }

    // The removed slot is NOT released or destroyed here: a
    // block in flight may still hold it through its snapshot.
    // It is destroyed when the last snapshot referencing it is
    // released.
    publishEditedChain(std::move(slots));

    return true;
}

void EffectsEngine::clearEffects()
{
    const juce::ScopedLock lock(editLock);

    publishEditedChain({});
}

void EffectsEngine::setEffectEnabled(
    const juce::String& effectId,
    bool enabled)
{
    // No lock and no republication: the flag itself is atomic
    // and the audio thread reads it per block.
    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return;

    for (auto& slot : snapshot->slots)
    {
        if (slot != nullptr && slot->info.id == effectId)
        {
            slot->enabled.store(enabled);
            slot->info.enabled = enabled;
            return;
        }
    }
}

void EffectsEngine::setEffectBypassed(
    const juce::String& effectId,
    bool bypassed)
{
    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return;

    for (auto& slot : snapshot->slots)
    {
        if (slot != nullptr && slot->info.id == effectId)
        {
            slot->bypassed.store(bypassed);
            slot->info.bypassed = bypassed;
            return;
        }
    }
}

void EffectsEngine::processBlock(
    juce::AudioBuffer<float>& audioBuffer,
    juce::MidiBuffer& midiBuffer)
{
    // Step 56: lock-free. Load the chain snapshot once; edits
    // published mid-block simply take effect from the next block.
    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return;

    for (auto& slot : snapshot->slots)
    {
        if (slot == nullptr || slot->processor == nullptr)
            continue;

        if (!slot->enabled.load() || slot->bypassed.load())
            continue;

        slot->processor->processBlock(
            audioBuffer,
            midiBuffer
        );
    }
}

std::vector<EffectsEngine::EffectInfo>
EffectsEngine::getEffects() const
{
    std::vector<EffectInfo> result;

    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return result;

    result.reserve(snapshot->slots.size());

    for (const auto& slot : snapshot->slots)
    {
        if (slot == nullptr)
            continue;

        EffectInfo info = slot->info;
        info.enabled = slot->enabled.load();
        info.bypassed = slot->bypassed.load();

        if (slot->hasPluginDescription)
        {
            info.hasPluginDescription = true;
            info.pluginManufacturer =
                slot->pluginDescription.manufacturerName;
            info.pluginFormat =
                slot->pluginDescription.pluginFormatName;
            info.pluginIdentifier =
                slot->pluginDescription.fileOrIdentifier;
            info.pluginIsInstrument =
                slot->pluginDescription.isInstrument;
        }

        result.push_back(info);
    }

    return result;
}

bool EffectsEngine::getEffectState(
    const juce::String& effectId,
    juce::MemoryBlock& state) const
{
    const auto snapshot = loadSnapshot();

    if (snapshot == nullptr)
        return false;

    for (auto& slot : snapshot->slots)
    {
        if (slot != nullptr && slot->info.id == effectId &&
            slot->processor != nullptr)
        {
            slot->processor->getStateInformation(state);
            return true;
        }
    }

    return false;
}

int EffectsEngine::getNumberOfEffects() const
{
    const auto snapshot = loadSnapshot();

    return snapshot != nullptr
        ? static_cast<int>(snapshot->slots.size())
        : 0;
}

double EffectsEngine::getSampleRate() const
{
    return currentSampleRate;
}

juce::String EffectsEngine::getLastError() const
{
    const juce::ScopedLock lock(editLock);
    return lastError;
}

std::unique_ptr<juce::AudioProcessor>
EffectsEngine::createEffect(EffectType type)
{
    if (type == EffectType::ThirdPartyPlugin)
    {
        lastError =
            "Use PluginHost to load third-party VST3 or AU effects.";

        return nullptr;
    }

    return std::make_unique<BuiltInEffectProcessor>(type);
}
