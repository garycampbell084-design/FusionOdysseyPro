#include "PluginHost.h"

PluginHost::PluginHost()
{
    initialize();
}

PluginHost::~PluginHost()
{
    savePluginList();
}

// Initialize plugin formats
void PluginHost::initialize()
{
    // JUCE 9 removed addDefaultFormats() - the free function replaces it
    // (same fix Gary approved for the first build).
    juce::addDefaultFormatsToManager(formatManager);

    loadPluginList();
}

// Get plugin database location
juce::File PluginHost::getPluginListFile() const
{
    auto folder =
        juce::File::getSpecialLocation(
            juce::File::userApplicationDataDirectory
        ).getChildFile("FusionDAW");

    folder.createDirectory();

    return folder.getChildFile("PluginList.xml");
}

// Scan installed plugins
void PluginHost::scanForPlugins()
{
    for (int formatIndex = 0;
         formatIndex < formatManager.getNumFormats();
         ++formatIndex)
    {
        auto* format = formatManager.getFormat(formatIndex);

        if (format == nullptr)
            continue;

        juce::FileSearchPath searchPaths =
            format->getDefaultLocationsToSearch();

        juce::PluginDirectoryScanner scanner(
            knownPlugins,
            *format,
            searchPaths,
            true,
            getPluginListFile().getSiblingFile(
                "PluginScanLock"
            )
        );

        juce::String pluginBeingScanned;

        while (scanner.scanNextFile(
            true,
            pluginBeingScanned))
        {
            juce::Logger::writeToLog(
                "FusionOdysseyPro scanning: " + pluginBeingScanned
            );
        }
    }

    savePluginList();
}

// Return available plugin names
juce::StringArray PluginHost::getAvailablePlugins() const
{
    juce::StringArray names;

    for (const auto& plugin : knownPlugins.getTypes())
    {
        names.add(plugin.name);
    }

    return names;
}

// Access plugin database
juce::KnownPluginList& PluginHost::getPluginList()
{
    return knownPlugins;
}

// Create a plugin instance
std::unique_ptr<juce::AudioPluginInstance>
PluginHost::createPlugin(
    const juce::PluginDescription& description,
    double sampleRate,
    int blockSize)
{
    juce::String errorMessage;

    auto instance = formatManager.createPluginInstance(
        description,
        sampleRate,
        blockSize,
        errorMessage
    );

    if (instance == nullptr)
    {
        juce::Logger::writeToLog(
            "Plugin loading failed: " + errorMessage
        );

        return nullptr;
    }

    juce::Logger::writeToLog(
        "Plugin loaded: " + description.name
    );

    return instance;
}

// Save plugin database
bool PluginHost::savePluginList()
{
    auto xml = knownPlugins.createXml();

    if (xml == nullptr)
        return false;

    return xml->writeTo(getPluginListFile());
}

// Load plugin database
bool PluginHost::loadPluginList()
{
    auto file = getPluginListFile();

    if (!file.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse(file);

    if (xml == nullptr)
        return false;

    knownPlugins.recreateFromXml(*xml);

    return true;
}
