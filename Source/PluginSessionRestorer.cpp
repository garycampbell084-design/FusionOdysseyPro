#include "PluginSessionRestorer.h"

namespace
{
    const juce::Identifier channelPluginsType("ChannelPlugins");
    const juce::Identifier channelType("Channel");
    const juce::Identifier slotType("Slot");
}

juce::String PluginSessionRestorer::LoadReport::summary() const
{
    if (restoredCount == 0 && missed.empty())
        return {};

    juce::String text;

    if (restoredCount > 0)
        text = "Restored " + juce::String(restoredCount) +
               " channel plugin(s).";

    if (!missed.empty())
    {
        if (text.isNotEmpty())
            text += " ";

        text += juce::String((int) missed.size()) +
                " could not be restored: ";

        bool first = true;

        for (const auto& miss : missed)
        {
            if (!first)
                text += "; ";

            first = false;

            text += miss.name + " (channel " +
                    juce::String(miss.channel + 1) + ": " +
                    miss.reason + ")";
        }

        text += ". Those slots were left empty - the project "
                "otherwise loaded normally.";
    }

    return text;
}

PluginSessionRestorer::PluginSessionRestorer(
    PluginHost& host,
    ProfessionalMixer& professionalMixer)
    : pluginHost(host),
      mixer(professionalMixer)
{
}

void PluginSessionRestorer::setAudioConfiguration(
    double sampleRate, int blockSize)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    currentBlockSize = juce::jmax(1, blockSize);
}

const juce::Identifier& PluginSessionRestorer::nodeType()
{
    return channelPluginsType;
}

const PluginSessionRestorer::LoadReport&
PluginSessionRestorer::getLastLoadReport() const
{
    return lastReport;
}

//==============================================================================
// Capture
//==============================================================================

juce::ValueTree PluginSessionRestorer::captureChannelPlugins() const
{
    juce::ValueTree root(channelPluginsType);

    for (int channel = 0;
         channel < ProfessionalMixer::maximumChannels;
         ++channel)
    {
        const auto effects = mixer.getChannelEffects(channel);

        if (effects.empty())
            continue;

        juce::ValueTree channelNode(channelType);
        channelNode.setProperty("index", channel, nullptr);

        for (const auto& effect : effects)
        {
            juce::ValueTree slot(slotType);

            slot.setProperty("name", effect.name, nullptr);
            slot.setProperty("enabled", effect.enabled, nullptr);
            slot.setProperty("bypassed", effect.bypassed, nullptr);

            if (effect.type ==
                EffectsEngine::EffectType::ThirdPartyPlugin)
            {
                slot.setProperty("kind", "plugin", nullptr);
                slot.setProperty(
                    "identified", effect.hasPluginDescription,
                    nullptr);
                slot.setProperty(
                    "manufacturer", effect.pluginManufacturer,
                    nullptr);
                slot.setProperty(
                    "format", effect.pluginFormat, nullptr);
                slot.setProperty(
                    "identifier", effect.pluginIdentifier,
                    nullptr);
                slot.setProperty(
                    "isInstrument", effect.pluginIsInstrument,
                    nullptr);

                juce::MemoryBlock state;

                if (mixer.getChannelEffectState(
                        channel, effect.id, state) &&
                    state.getSize() > 0)
                {
                    slot.setProperty(
                        "state", state.toBase64Encoding(), nullptr);
                }
            }
            else
            {
                slot.setProperty("kind", "builtin", nullptr);
                slot.setProperty(
                    "effectType",
                    static_cast<int>(effect.type),
                    nullptr);
            }

            channelNode.appendChild(slot, nullptr);
        }

        root.appendChild(channelNode, nullptr);
    }

    return root;
}

//==============================================================================
// Restore
//==============================================================================

PluginSessionRestorer::LoadReport
PluginSessionRestorer::restoreChannelPlugins(
    const juce::ValueTree& node)
{
    lastReport = LoadReport();

    // A load replaces the chains wholesale: whatever the
    // channels currently hold belongs to the previous project.
    for (int channel = 0;
         channel < ProfessionalMixer::maximumChannels;
         ++channel)
        mixer.clearChannelEffects(channel);

    if (!node.hasType(channelPluginsType))
        return lastReport;

    for (const auto channelNode : node)
    {
        if (!channelNode.hasType(channelType))
            continue;

        const int channel = static_cast<int>(
            channelNode.getProperty("index", -1));

        if (channel < 0 ||
            channel >= ProfessionalMixer::maximumChannels)
        {
            lastReport.missed.push_back({
                channel,
                "(unknown)",
                "the project names an invalid mixer channel" });
            continue;
        }

        for (const auto slot : channelNode)
        {
            if (!slot.hasType(slotType))
                continue;

            const juce::String name =
                slot.getProperty("name", "Plugin").toString();
            const juce::String kind =
                slot.getProperty("kind", "").toString();
            const bool enabled = static_cast<bool>(
                slot.getProperty("enabled", true));
            const bool bypassed = static_cast<bool>(
                slot.getProperty("bypassed", false));

            if (kind == "builtin")
            {
                const int typeValue = static_cast<int>(
                    slot.getProperty("effectType", -1));

                const bool validType =
                    typeValue >= 0 &&
                    typeValue <
                        static_cast<int>(
                            EffectsEngine::EffectType::ThirdPartyPlugin);

                if (!validType)
                {
                    lastReport.missed.push_back({
                        channel, name,
                        "unknown built-in effect type in the "
                        "project file" });
                    continue;
                }

                if (mixer.addChannelEffect(
                        channel,
                        static_cast<EffectsEngine::EffectType>(
                            typeValue),
                        name))
                {
                    ++lastReport.restoredCount;
                    applySlotFlags(channel, enabled, bypassed);
                }
                else
                {
                    lastReport.missed.push_back({
                        channel, name, mixer.getLastError() });
                }

                continue;
            }

            if (kind == "plugin")
            {
                const juce::String identifier =
                    slot.getProperty("identifier", "").toString();
                const bool identified = static_cast<bool>(
                    slot.getProperty("identified", false));

                if (!identified || identifier.isEmpty())
                {
                    lastReport.missed.push_back({
                        channel, name,
                        "no plugin identity was saved for this "
                        "slot, so it cannot be recreated" });
                    continue;
                }

                juce::PluginDescription description;
                description.name = name;
                description.manufacturerName =
                    slot.getProperty("manufacturer", "").toString();
                description.pluginFormatName =
                    slot.getProperty("format", "").toString();
                description.fileOrIdentifier = identifier;
                description.isInstrument = static_cast<bool>(
                    slot.getProperty("isInstrument", false));

                auto instance = pluginHost.createPlugin(
                    description,
                    currentSampleRate,
                    currentBlockSize);

                if (instance == nullptr)
                {
                    // Fall back to the scanned list: the saved
                    // description may be missing fields the
                    // format needs, while the list's own entry
                    // for the same identifier is complete.
                    for (const auto& known :
                         pluginHost.getPluginList().getTypes())
                    {
                        if (known.fileOrIdentifier == identifier)
                        {
                            instance = pluginHost.createPlugin(
                                known,
                                currentSampleRate,
                                currentBlockSize);

                            if (instance != nullptr)
                                description = known;

                            break;
                        }
                    }
                }

                if (instance == nullptr)
                {
                    lastReport.missed.push_back({
                        channel, name,
                        "the plugin was not found on this "
                        "machine or failed to load" });
                    continue;
                }

                const juce::String stateText =
                    slot.getProperty("state", "").toString();

                if (stateText.isNotEmpty())
                {
                    juce::MemoryBlock state;
                    state.fromBase64Encoding(stateText);

                    if (state.getSize() > 0)
                    {
                        instance->setStateInformation(
                            state.getData(),
                            static_cast<int>(state.getSize()));
                    }
                }

                if (mixer.addChannelPlugin(
                        channel,
                        std::move(instance),
                        name,
                        description))
                {
                    ++lastReport.restoredCount;
                    applySlotFlags(channel, enabled, bypassed);
                }
                else
                {
                    lastReport.missed.push_back({
                        channel, name, mixer.getLastError() });
                }

                continue;
            }

            lastReport.missed.push_back({
                channel, name,
                "unknown slot kind in the project file" });
        }
    }

    return lastReport;
}

void PluginSessionRestorer::applySlotFlags(
    int channel,
    bool enabled,
    bool bypassed)
{
    // The slot just rebuilt is the last one in the channel's
    // chain (both add paths append).
    const auto effects = mixer.getChannelEffects(channel);

    if (effects.empty())
        return;

    const auto& added = effects.back();

    mixer.setChannelEffectEnabled(channel, added.id, enabled);
    mixer.setChannelEffectBypassed(channel, added.id, bypassed);
}
