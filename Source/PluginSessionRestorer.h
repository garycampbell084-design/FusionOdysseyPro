#pragma once

#include <JuceHeader.h>
#include <vector>

#include "PluginHost.h"
#include "ProfessionalMixer.h"

//==============================================================================
// FusionDAW - PluginSessionRestorer (Completion Item 3; Step 50
// enhancement, audit item 6 - restorer half)
//
// Until now ProjectManager saved plugin DESCRIPTIONS (the known
// plugin list) and explicitly did not re-instantiate anything on
// load, so a reopened project silently lost every hosted plugin
// in its mixer channels. This class closes that half of the gap:
//
//   Capture (save): for every ProfessionalMixer channel with a
//   non-empty insert chain, one Slot node per effect - built-ins
//   by effect type, hosted plugins by their saved
//   PluginDescription (name / manufacturer / format / identifier)
//   plus a base64 state blob from the processor's
//   getStateInformation. Written into the project file by
//   ProjectManager as a "ChannelPlugins" node - an ADDITIVE
//   extension: project files without the node load exactly as
//   before, and files with it load in older builds with the node
//   simply ignored.
//
//   Restore (load): every channel chain is cleared first (a load
//   replaces the chains wholesale, like tracks and clips), then
//   each saved slot is rebuilt - built-ins through
//   ProfessionalMixer::addChannelEffect, hosted plugins through
//   PluginHost::createPlugin at the current sample rate / block
//   size with their state blob reapplied, inserted through
//   addChannelPlugin with the description recorded again so the
//   NEXT save captures them too. Enabled / bypassed flags are
//   reapplied to the rebuilt slots.
//
//   A plugin that cannot be found or fails to load NEVER fails
//   the project load: the slot is left empty and the miss is
//   recorded in the LoadReport (channel, plugin name, reason),
//   which ProjectManager keeps from the last load and the
//   session surfaces on the window's status line.
//
// Honest limits:
//   - Built-in effect processors carry no editable state in this
//     codebase (fixed starting points - see EffectsEngine), so
//     type + flags fully restore them; no state blob is stored
//     for built-ins.
//   - A hosted processor loaded WITHOUT a description (a bare
//     addChannelPlugin call) cannot be recreated; it is captured
//     as an unidentified plugin slot and reported as missed on
//     load rather than silently dropped at save time.
//   - Instrument slots (InstrumentEngine / VirtualInstrumentRack)
//     are not mixer channels and are not covered here.
//==============================================================================

class PluginSessionRestorer
{
public:
    struct MissedPlugin
    {
        int channel = -1;
        juce::String name;
        juce::String reason;
    };

    struct LoadReport
    {
        int restoredCount = 0;
        std::vector<MissedPlugin> missed;

        bool hasMisses() const { return !missed.empty(); }

        // One-line human summary for the status line; empty
        // when nothing was restored and nothing was missed.
        juce::String summary() const;
    };

    PluginSessionRestorer(PluginHost& pluginHost,
                          ProfessionalMixer& mixer);

    // The audio configuration hosted plugins are created with
    // on restore (the device's, set by the session before a
    // load; defaults are the standalone values).
    void setAudioConfiguration(double sampleRate, int blockSize);

    // The project-file node type for the captured chains.
    static const juce::Identifier& nodeType();

    // Save side: the "ChannelPlugins" node for the mixer's
    // current channel chains (empty of children when no channel
    // has any effect).
    juce::ValueTree captureChannelPlugins() const;

    // Load side: clears all channel chains, then rebuilds from
    // the node. Never fails wholesale - per-slot failures land
    // in the returned report.
    LoadReport restoreChannelPlugins(const juce::ValueTree& node);

    const LoadReport& getLastLoadReport() const;

private:
    PluginHost& pluginHost;
    ProfessionalMixer& mixer;

    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;

    LoadReport lastReport;

    void applySlotFlags(
        int channel,
        bool enabled,
        bool bypassed
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        PluginSessionRestorer
    )
};
