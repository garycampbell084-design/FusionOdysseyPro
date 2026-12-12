#pragma once

#include <JuceHeader.h>

class PluginHost
{
public:
    PluginHost();
    ~PluginHost();

    bool initialize();
    void shutdown();

    juce::KnownPluginList& getPluginList();

private:
    juce::KnownPluginList pluginList;
    juce::AudioPluginFormatManager formatManager;

    PluginHost(const PluginHost&) = delete;
    PluginHost& operator=(const PluginHost&) = delete;

   #if JUCE_CHECK_MEMORY_LEAKS
    juce::LeakedObjectDetector<PluginHost> leakDetector;
   #endif
};
