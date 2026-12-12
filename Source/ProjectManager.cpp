#include "ProjectManager.h"

namespace
{
    const juce::Identifier projectType("FusionProject");
    const juce::Identifier tracksType("Tracks");
    const juce::Identifier trackType("Track");
    const juce::Identifier clipsType("Clips");
    const juce::Identifier clipType("Clip");
    const juce::Identifier mixerType("Mixer");
    const juce::Identifier mixerTrackType("MixerTrack");
    const juce::Identifier pluginsType("Plugins");
    const juce::Identifier pluginType("Plugin");
}

ProjectManager::ProjectManager(
    TrackManager& tracks,
    TimelineClipManager& clips,
    MixerEngine& mixer,
    Arrangement& arrangementRef,
    PluginHost& host)
    : trackManager(tracks),
      clipManager(clips),
      mixerEngine(mixer),
      arrangement(arrangementRef),
      pluginHost(host),
      recoveryFile(
          juce::File::getSpecialLocation(
              juce::File::tempDirectory)
              .getChildFile("FusionDAWRecovery.fusionproj"))
{
}

void ProjectManager::setProjectName(const juce::String& name)
{
    projectName = name.isNotEmpty() ? name : "Untitled Project";
}

juce::String ProjectManager::getProjectName() const
{
    return projectName;
}

//==============================================================================
// Save / load
//==============================================================================

bool ProjectManager::saveProject(const juce::File& destination)
{
    lastError.clear();

    if (destination == juce::File())
    {
        lastError = "Invalid project destination.";
        return false;
    }

    auto xml = buildProjectTree().createXml();

    if (xml == nullptr)
    {
        lastError = "Could not build the project document.";
        return false;
    }

    destination.getParentDirectory().createDirectory();

    if (!xml->writeTo(destination))
    {
        lastError =
            "Could not write the project file: " +
            destination.getFullPathName();

        return false;
    }

    return true;
}

bool ProjectManager::loadProject(const juce::File& source)
{
    lastError.clear();
    loadedPluginNames.clear();

    if (!source.existsAsFile())
    {
        lastError =
            "Project file does not exist: " +
            source.getFullPathName();

        return false;
    }

    auto xml = juce::XmlDocument::parse(source);

    if (xml == nullptr)
    {
        lastError = "The project file is not valid XML.";
        return false;
    }

    const auto tree = juce::ValueTree::fromXml(*xml);

    if (!tree.hasType(projectType))
    {
        lastError = "The file is not a FusionOdysseyPro project.";
        return false;
    }

    return applyProjectTree(tree);
}

//==============================================================================
// Autosave / recovery
//==============================================================================

void ProjectManager::setRecoveryFile(const juce::File& file)
{
    recoveryFile = file;
}

void ProjectManager::setPluginRestorer(
    PluginSessionRestorer* restorer)
{
    pluginRestorer = restorer;
}

bool ProjectManager::hasPluginLoadReport() const
{
    return pluginReportValid;
}

const PluginSessionRestorer::LoadReport&
ProjectManager::getLastPluginLoadReport() const
{
    return lastPluginReport;
}

juce::File ProjectManager::getRecoveryFile() const
{
    return recoveryFile;
}

bool ProjectManager::autosave()
{
    return saveProject(recoveryFile);
}

bool ProjectManager::hasRecovery() const
{
    return recoveryFile.existsAsFile();
}

bool ProjectManager::loadRecovery()
{
    if (!hasRecovery())
    {
        lastError = "There is no recovery file.";
        return false;
    }

    return loadProject(recoveryFile);
}

void ProjectManager::deleteRecovery()
{
    recoveryFile.deleteFile();
}

juce::StringArray
ProjectManager::getLoadedPluginDescriptions() const
{
    return loadedPluginNames;
}

juce::String ProjectManager::getLastError() const
{
    return lastError;
}

//==============================================================================
// Tree building
//==============================================================================

juce::ValueTree ProjectManager::buildProjectTree() const
{
    juce::ValueTree tree(projectType);

    tree.setProperty("name", projectName, nullptr);
    tree.setProperty("tempo", arrangement.getTempo(), nullptr);
    tree.setProperty(
        "timeSignatureNumerator",
        arrangement.getTimeSignatureNumerator(),
        nullptr
    );
    tree.setProperty(
        "timeSignatureDenominator",
        arrangement.getTimeSignatureDenominator(),
        nullptr
    );

    // Tracks ------------------------------------------------------------
    juce::ValueTree tracksNode(tracksType);

    for (const auto& track : trackManager.getTracks())
    {
        juce::ValueTree node(trackType);

        node.setProperty("id", track.id.toString(), nullptr);
        node.setProperty("name", track.name, nullptr);
        node.setProperty(
            "type", static_cast<int>(track.type), nullptr);
        node.setProperty("volume", track.volume, nullptr);
        node.setProperty("pan", track.pan, nullptr);
        node.setProperty("muted", track.muted, nullptr);
        node.setProperty("solo", track.solo, nullptr);
        node.setProperty("armed", track.armed, nullptr);
        node.setProperty(
            "inputPath", track.inputPathName, nullptr);
        node.setProperty(
            "colour", track.colour.toString(), nullptr);

        tracksNode.appendChild(node, nullptr);
    }

    tree.appendChild(tracksNode, nullptr);

    // Clips -------------------------------------------------------------
    juce::ValueTree clipsNode(clipsType);

    for (auto* clip : clipManager.getAllClips())
    {
        if (clip == nullptr)
            continue;

        juce::ValueTree node(clipType);

        node.setProperty("id", clip->getClipId(), nullptr);
        node.setProperty("name", clip->getClipName(), nullptr);
        node.setProperty(
            "type",
            static_cast<int>(clip->getClipType()),
            nullptr
        );
        node.setProperty(
            "sourceFile",
            clip->getSourceFile().getFullPathName(),
            nullptr
        );
        node.setProperty("start", clip->getStartTime(), nullptr);
        node.setProperty("duration", clip->getDuration(), nullptr);
        node.setProperty(
            "sourceOffset", clip->getSourceOffset(), nullptr);
        node.setProperty("gain", clip->getClipGain(), nullptr);
        node.setProperty("muted", clip->isMuted(), nullptr);
        node.setProperty(
            "colour", clip->getClipColour().toString(), nullptr);
        node.setProperty("fadeIn", clip->getFadeIn(), nullptr);
        node.setProperty("fadeOut", clip->getFadeOut(), nullptr);

        clipsNode.appendChild(node, nullptr);
    }

    tree.appendChild(clipsNode, nullptr);

    // Mixer -------------------------------------------------------------
    juce::ValueTree mixerNode(mixerType);

    mixerNode.setProperty(
        "masterVolume", mixerEngine.getMasterVolume(), nullptr);

    for (int track = 0; track < MixerEngine::maximumTracks; ++track)
    {
        juce::ValueTree node(mixerTrackType);

        node.setProperty("index", track, nullptr);
        node.setProperty(
            "volume", mixerEngine.getTrackVolume(track), nullptr);
        node.setProperty(
            "pan", mixerEngine.getTrackPan(track), nullptr);
        node.setProperty(
            "muted", mixerEngine.isTrackMuted(track), nullptr);
        node.setProperty(
            "solo", mixerEngine.isTrackSolo(track), nullptr);
        node.setProperty(
            "outputBus",
            mixerEngine.getTrackOutputBus(track),
            nullptr
        );

        for (int bus = 0; bus < MixerEngine::maximumBuses; ++bus)
        {
            node.setProperty(
                "send" + juce::String(bus),
                mixerEngine.getSendLevel(track, bus),
                nullptr
            );
        }

        mixerNode.appendChild(node, nullptr);
    }

    tree.appendChild(mixerNode, nullptr);

    // Plugins -----------------------------------------------------------
    juce::ValueTree pluginsNode(pluginsType);

    for (const auto& description :
         pluginHost.getPluginList().getTypes())
    {
        juce::ValueTree node(pluginType);

        node.setProperty("name", description.name, nullptr);
        node.setProperty(
            "manufacturer", description.manufacturerName, nullptr);
        node.setProperty(
            "format", description.pluginFormatName, nullptr);
        node.setProperty(
            "identifier", description.fileOrIdentifier, nullptr);
        node.setProperty(
            "isInstrument", description.isInstrument, nullptr);

        pluginsNode.appendChild(node, nullptr);
    }

    tree.appendChild(pluginsNode, nullptr);

    // Completion Item 3: the per-channel insert chains, when a
    // restorer is bound. Additive - older builds ignore the
    // node, and files without it load unchanged.
    if (pluginRestorer != nullptr)
    {
        tree.appendChild(
            pluginRestorer->captureChannelPlugins(), nullptr);
    }

    return tree;
}

//==============================================================================
// Tree application
//==============================================================================

bool ProjectManager::applyProjectTree(const juce::ValueTree& tree)
{
    projectName =
        tree.getProperty("name", "Untitled Project").toString();

    arrangement.setTempo(
        static_cast<double>(tree.getProperty("tempo", 120.0)));

    arrangement.setTimeSignature(
        static_cast<int>(
            tree.getProperty("timeSignatureNumerator", 4)),
        static_cast<int>(
            tree.getProperty("timeSignatureDenominator", 4))
    );

    // Tracks ------------------------------------------------------------
    trackManager.clearTracks();

    const auto tracksNode = tree.getChildWithName(tracksType);

    if (tracksNode.isValid())
    {
        for (const auto node : tracksNode)
        {
            const auto type = static_cast<TrackType>(
                static_cast<int>(node.getProperty("type", 0)));

            auto& track = trackManager.addTrack(
                type,
                node.getProperty("name", "Track").toString()
            );

            const juce::String savedId =
                node.getProperty("id").toString();

            if (savedId.isNotEmpty())
                track.id = juce::Uuid(savedId);

            track.volume = static_cast<float>(
                node.getProperty("volume", 1.0));
            track.pan = static_cast<float>(
                node.getProperty("pan", 0.0));
            track.muted = static_cast<bool>(
                node.getProperty("muted", false));
            track.solo = static_cast<bool>(
                node.getProperty("solo", false));
            track.armed = static_cast<bool>(
                node.getProperty("armed", false));
            track.inputPathName =
                node.getProperty("inputPath", "").toString();

            const juce::String colour =
                node.getProperty("colour").toString();

            if (colour.isNotEmpty())
                track.colour = juce::Colour::fromString(colour);
        }
    }

    // Clips -------------------------------------------------------------
    clipManager.removeAllClips();

    const auto clipsNode = tree.getChildWithName(clipsType);

    if (clipsNode.isValid())
    {
        for (const auto node : clipsNode)
        {
            const bool isMidi =
                static_cast<int>(node.getProperty("type", 0)) ==
                static_cast<int>(TimelineClip::ClipType::MIDI);

            const juce::String name =
                node.getProperty("name", "Clip").toString();

            TimelineClip* clip = isMidi
                ? clipManager.addMidiClip(name)
                : clipManager.addAudioClip(name);

            if (clip == nullptr)
                continue;

            const juce::String sourcePath =
                node.getProperty("sourceFile").toString();

            if (!isMidi && sourcePath.isNotEmpty())
            {
                const juce::File sourceFile(sourcePath);

                if (sourceFile.existsAsFile())
                {
                    clip->loadAudioFile(sourceFile);
                }
                else if (lastError.isEmpty())
                {
                    lastError =
                        "Clip audio file is missing: " + sourcePath;
                }
            }

            clip->setStartTime(
                static_cast<double>(node.getProperty("start", 0.0)));
            clip->setDuration(static_cast<double>(
                node.getProperty("duration", 5.0)));
            clip->setSourceOffset(static_cast<double>(
                node.getProperty("sourceOffset", 0.0)));
            clip->setClipGain(static_cast<float>(
                node.getProperty("gain", 1.0)));
            clip->setMuted(static_cast<bool>(
                node.getProperty("muted", false)));

            const juce::String colour =
                node.getProperty("colour").toString();

            if (colour.isNotEmpty())
                clip->setClipColour(
                    juce::Colour::fromString(colour));

            clip->setFadeIn(static_cast<double>(
                node.getProperty("fadeIn", 0.0)));
            clip->setFadeOut(static_cast<double>(
                node.getProperty("fadeOut", 0.0)));
        }
    }

    // Mixer -------------------------------------------------------------
    const auto mixerNode = tree.getChildWithName(mixerType);

    if (mixerNode.isValid())
    {
        mixerEngine.setMasterVolume(static_cast<float>(
            mixerNode.getProperty("masterVolume", 1.0)));

        for (const auto node : mixerNode)
        {
            const int track = static_cast<int>(
                node.getProperty("index", -1));

            if (track < 0 || track >= MixerEngine::maximumTracks)
                continue;

            mixerEngine.setTrackVolume(track, static_cast<float>(
                node.getProperty("volume", 1.0)));
            mixerEngine.setTrackPan(track, static_cast<float>(
                node.getProperty("pan", 0.0)));
            mixerEngine.setTrackMuted(track, static_cast<bool>(
                node.getProperty("muted", false)));
            mixerEngine.setTrackSolo(track, static_cast<bool>(
                node.getProperty("solo", false)));
            mixerEngine.setTrackOutputBus(track, static_cast<int>(
                node.getProperty("outputBus", -1)));

            for (int bus = 0; bus < MixerEngine::maximumBuses; ++bus)
            {
                mixerEngine.setSendLevel(
                    track,
                    bus,
                    static_cast<float>(node.getProperty(
                        "send" + juce::String(bus), 0.0))
                );
            }
        }
    }

    // Plugins (read back only - see the header note) --------------------
    const auto pluginsNode = tree.getChildWithName(pluginsType);

    if (pluginsNode.isValid())
    {
        for (const auto node : pluginsNode)
        {
            loadedPluginNames.add(
                node.getProperty("name").toString());
        }
    }

    // Completion Item 3: rebuild the channel insert chains from
    // the ChannelPlugins section, when the file has one and a
    // restorer is bound. Missed plugins land in the load
    // report; they never fail the load.
    pluginReportValid = false;

    const auto channelPluginsNode =
        tree.getChildWithName(PluginSessionRestorer::nodeType());

    if (channelPluginsNode.isValid() && pluginRestorer != nullptr)
    {
        lastPluginReport = pluginRestorer->restoreChannelPlugins(
            channelPluginsNode);
        pluginReportValid = true;
    }

    return true;
}
