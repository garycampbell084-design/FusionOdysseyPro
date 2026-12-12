#pragma once

#include <JuceHeader.h>
#include <array>
#include <memory>

#include "IOConfiguration.h"

//==============================================================================
// FusionDAW - IOPathResolver (Audio Engine pass, audit item 1)
//
// Turns the I/O Setup model (IOConfiguration: named input / output /
// bus paths mapped to device channels) into the concrete channel
// mapping the audio path consumes. Before this class existed the
// configuration was data plus a dialog only - nothing in the
// callback read it (see the audit's Session setup & I/O row).
//
// Resolution rules (all derived from ACTIVE paths only; inactive
// paths are hidden from routing, exactly as IOConfiguration states):
//
//   Capture mapping - the ordered list of device channels the
//   recorder receives. It is the union of the channels covered by
//   every active input path, in path order (a mono path covers one
//   channel, a stereo path two), duplicates removed. With the
//   factory defaults ("In 1-2" stereo at 0, "In 1" mono at 0,
//   "In 2" mono at 1) the union is {0, 1} - exactly the pair the
//   engine always captured before named paths existed, so a
//   default setup reproduces the old behaviour channel for channel.
//
//   Main output - the mix bus is written to the active output path
//   named "Main Out" when one exists (the Pro Tools monitor-path
//   convention the factory defaults follow), otherwise to the
//   first active output path. The mix's channels 0..count-1 land
//   on the path's device channels; every other device channel
//   stays silent. Factory defaults put the main path at stereo
//   channel 0 - again exactly the old behaviour on a stereo device.
//
// The resolved mapping is published as an immutable Snapshot via
// the same atomic shared_ptr pattern AudioPlaybackEngine uses for
// its clip list: setConfiguration() runs on a control thread, the
// audio callback loads the snapshot once per block and never locks
// or allocates. Named-path lookups (resolveInputPath /
// resolveOutputPath) read the stored configuration copy and are
// control-thread calls for UI and project code.
//==============================================================================

class IOPathResolver
{
public:
    static constexpr int maximumDeviceChannels = 64;

    struct Snapshot
    {
        // False until the first setConfiguration() call: the
        // engine then runs its legacy all-active-channels path,
        // so standalone configurations that never heard of I/O
        // Setup behave exactly as before.
        bool configured = false;

        // The recorder's channel i is fed from device channel
        // captureDeviceChannels[i]. Only the first
        // captureChannelCount entries are meaningful.
        std::array<int, maximumDeviceChannels> captureDeviceChannels {};
        int captureChannelCount = 0;

        // The mix is written to device channels
        // [mainOutputFirstChannel, + mainOutputChannelCount).
        // mainOutputChannelCount is 0 when no active output path
        // exists (the mix then goes nowhere - silence out).
        int mainOutputFirstChannel = -1;
        int mainOutputChannelCount = 0;
    };

    IOPathResolver() = default;

    // Replaces the configuration and republishes the resolved
    // snapshot. Control thread only; safe to call while the audio
    // callback runs (publication is an atomic snapshot swap).
    void setConfiguration(const IOConfiguration& configuration);

    // Back to the unconfigured state (engine legacy behaviour).
    void clearConfiguration();

    bool isConfigured() const;

    // The current snapshot (never null). Audio-thread safe.
    std::shared_ptr<const Snapshot> getSnapshot() const;

    //==========================================================================
    // Control-thread convenience accessors (read the current snapshot)

    int getCaptureChannelCount() const;
    int getCaptureDeviceChannel(int captureIndex) const;
    int getMainOutputFirstChannel() const;
    int getMainOutputChannelCount() const;

    //==========================================================================
    // Named resolution against the stored configuration. Returns
    // false when the name is unknown or the path is inactive.

    bool resolveInputPath(const juce::String& name,
                          int& firstDeviceChannel,
                          int& channelCount) const;

    bool resolveOutputPath(const juce::String& name,
                           int& firstDeviceChannel,
                           int& channelCount) const;

private:
    IOConfiguration configuration;
    bool hasConfiguration = false;

    std::shared_ptr<const Snapshot> snapshot {
        std::make_shared<Snapshot>()
    };

    static std::shared_ptr<const Snapshot>
        buildSnapshot(const IOConfiguration& configuration);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IOPathResolver)
};
