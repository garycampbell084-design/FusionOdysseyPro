#pragma once

#include <JuceHeader.h>
#include <memory>

class PluginHost
{
public:
    PluginHost();
    ~PluginHost();

    void initialize();

    void scanForPlugins();

    juce::StringArray getAvailablePlugins() const;

    juce::KnownPluginList& getPluginList();

    std::unique_ptr<juce::AudioPluginInstance> createPlugin(
        const juce::PluginDescription& description,
        double sampleRate,
        int blockSize
    );

    bool savePluginList();
    bool loadPluginList();

private:
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;

    juce::File getPluginListFile() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginHost)
};
