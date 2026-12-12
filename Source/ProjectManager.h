#pragma once

#include <JuceHeader.h>
#include <vector>

#include "TrackManager.h"
#include "TimelineClipManager.h"
#include "MixerEngine.h"
#include "Arrangement.h"
#include "PluginHost.h"
#include "PluginSessionRestorer.h"

//==============================================================================
// FusionDAW - ProjectManager (Step 50)
//
// Saves and loads a complete project as an XML document (a JUCE
// ValueTree written through createXml), capturing:
//
//   - project name, tempo and time signature (Arrangement)
//   - the track list (TrackManager): id, name, type, volume, pan,
//     mute, solo, armed, colour
//   - the clip list (TimelineClipManager): id, name, type, source
//     file, start, duration, source offset, gain, mute, colour and
//     fade in / out
//   - mixer settings (MixerEngine): per-track volume, pan, mute,
//     solo, output bus and all eight send levels, plus master volume
//   - the known plugin list (PluginHost): name, manufacturer, format
//     and identifier for every scanned plugin
//
// Save -> clear -> load restores the same values (verified by the
// Step 53 integration tests).
//
// Plugin descriptions are saved and read back (see
// getLoadedPluginDescriptions) but are NOT re-instantiated on load -
// creating plugin instances stays with PluginHost / the instrument
// engines, which need a running audio configuration.
//
// ChannelPlugins (Completion Item 3, additive): when a
// PluginSessionRestorer is bound, save also writes the mixer's
// per-channel insert chains (built-in types, hosted plugin
// descriptions and state blobs) and load rebuilds them through
// the restorer - a plugin that cannot be restored is reported
// in the load report, never fatal. Without a bound restorer the
// section is not written; files without the section load
// exactly as before, and files with it load in older builds
// with the section simply ignored.
//
// Autosave writes the same document to a recovery file so a crashed
// session can be brought back with loadRecovery().
//==============================================================================

class ProjectManager
{
public:
    ProjectManager(
        TrackManager& trackManager,
        TimelineClipManager& clipManager,
        MixerEngine& mixerEngine,
        Arrangement& arrangement,
        PluginHost& pluginHost
    );

    void setProjectName(const juce::String& name);
    juce::String getProjectName() const;

    bool saveProject(const juce::File& destination);
    bool loadProject(const juce::File& source);

    //==========================================================================
    // Completion Item 3: binds the restorer used for the
    // ChannelPlugins section (see the class note). Optional -
    // with none bound, projects save and load exactly as before.

    void setPluginRestorer(PluginSessionRestorer* restorer);

    // The report from the most recent load that carried a
    // ChannelPlugins section (hasPluginLoadReport is false when
    // the loaded file had none, or no restorer is bound).
    bool hasPluginLoadReport() const;
    const PluginSessionRestorer::LoadReport&
        getLastPluginLoadReport() const;

    //==========================================================================
    // Autosave / recovery

    // Default: <temp directory>/FusionDAWRecovery.fusionproj
    void setRecoveryFile(const juce::File& file);
    juce::File getRecoveryFile() const;

    bool autosave();
    bool hasRecovery() const;
    bool loadRecovery();
    void deleteRecovery();

    //==========================================================================

    // Names of the plugins whose descriptions were stored in the
    // last loaded project (empty after a save-only session).
    juce::StringArray getLoadedPluginDescriptions() const;

    juce::String getLastError() const;

private:
    TrackManager& trackManager;
    TimelineClipManager& clipManager;
    MixerEngine& mixerEngine;
    Arrangement& arrangement;
    PluginHost& pluginHost;

    PluginSessionRestorer* pluginRestorer = nullptr;
    PluginSessionRestorer::LoadReport lastPluginReport;
    bool pluginReportValid = false;

    juce::String projectName = "Untitled Project";
    juce::File recoveryFile;

    juce::StringArray loadedPluginNames;

    juce::String lastError;

    juce::ValueTree buildProjectTree() const;
    bool applyProjectTree(const juce::ValueTree& tree);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ProjectManager
    )
};
