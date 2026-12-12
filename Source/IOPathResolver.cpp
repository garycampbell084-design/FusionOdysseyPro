#include "IOPathResolver.h"

#include <atomic>

//==============================================================================

void IOPathResolver::setConfiguration(
    const IOConfiguration& newConfiguration)
{
    configuration = newConfiguration;
    hasConfiguration = true;

    std::atomic_store(&snapshot, buildSnapshot(configuration));
}

void IOPathResolver::clearConfiguration()
{
    hasConfiguration = false;

    std::atomic_store(
        &snapshot,
        std::shared_ptr<const Snapshot>(std::make_shared<Snapshot>()));
}

bool IOPathResolver::isConfigured() const
{
    return hasConfiguration;
}

std::shared_ptr<const IOPathResolver::Snapshot>
    IOPathResolver::getSnapshot() const
{
    return std::atomic_load(&snapshot);
}

//==============================================================================

int IOPathResolver::getCaptureChannelCount() const
{
    return getSnapshot()->captureChannelCount;
}

int IOPathResolver::getCaptureDeviceChannel(int captureIndex) const
{
    const auto current = getSnapshot();

    if (captureIndex < 0 || captureIndex >= current->captureChannelCount)
        return -1;

    return current->captureDeviceChannels[(size_t) captureIndex];
}

int IOPathResolver::getMainOutputFirstChannel() const
{
    return getSnapshot()->mainOutputFirstChannel;
}

int IOPathResolver::getMainOutputChannelCount() const
{
    return getSnapshot()->mainOutputChannelCount;
}

//==============================================================================

bool IOPathResolver::resolveInputPath(const juce::String& name,
                                      int& firstDeviceChannel,
                                      int& channelCount) const
{
    if (! hasConfiguration)
        return false;

    const int index = configuration.findInputIndex(name);

    if (index < 0)
        return false;

    const auto path = configuration.getInput(index);

    if (! path.active)
        return false;

    firstDeviceChannel = path.deviceChannel;
    channelCount = path.isStereo() ? 2 : 1;
    return true;
}

bool IOPathResolver::resolveOutputPath(const juce::String& name,
                                       int& firstDeviceChannel,
                                       int& channelCount) const
{
    if (! hasConfiguration)
        return false;

    const int index = configuration.findOutputIndex(name);

    if (index < 0)
        return false;

    const auto path = configuration.getOutput(index);

    if (! path.active)
        return false;

    firstDeviceChannel = path.deviceChannel;
    channelCount = path.isStereo() ? 2 : 1;
    return true;
}

//==============================================================================

std::shared_ptr<const IOPathResolver::Snapshot>
    IOPathResolver::buildSnapshot(const IOConfiguration& config)
{
    auto result = std::make_shared<Snapshot>();
    result->configured = true;

    // Capture mapping: the union of the channels covered by the
    // active input paths, in path order, duplicates removed.
    int captureCount = 0;

    for (int i = 0; i < config.getNumInputs(); ++i)
    {
        const auto path = config.getInput(i);

        if (! path.active)
            continue;

        const int pathChannels = path.isStereo() ? 2 : 1;

        for (int k = 0; k < pathChannels; ++k)
        {
            const int deviceChannel = path.deviceChannel + k;

            if (deviceChannel < 0 ||
                deviceChannel >= maximumDeviceChannels)
                continue;

            bool alreadyMapped = false;

            for (int m = 0; m < captureCount; ++m)
                if (result->captureDeviceChannels[(size_t) m]
                        == deviceChannel)
                    alreadyMapped = true;

            if (! alreadyMapped &&
                captureCount < maximumDeviceChannels)
            {
                result->captureDeviceChannels[(size_t) captureCount]
                    = deviceChannel;
                ++captureCount;
            }
        }
    }

    result->captureChannelCount = captureCount;

    // Main output: the active "Main Out" path when one exists,
    // otherwise the first active output path.
    int mainIndex = config.findOutputIndex("Main Out");

    if (mainIndex >= 0 && ! config.getOutput(mainIndex).active)
        mainIndex = -1;

    if (mainIndex < 0)
    {
        for (int i = 0; i < config.getNumOutputs(); ++i)
        {
            if (config.getOutput(i).active)
            {
                mainIndex = i;
                break;
            }
        }
    }

    if (mainIndex >= 0)
    {
        const auto mainPath = config.getOutput(mainIndex);
        result->mainOutputFirstChannel = mainPath.deviceChannel;
        result->mainOutputChannelCount = mainPath.isStereo() ? 2 : 1;
    }

    return result;
}
