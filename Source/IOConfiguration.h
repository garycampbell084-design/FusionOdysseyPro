#pragma once

#include <JuceHeader.h>
#include <vector>

//==============================================================================
// FusionDAW - IOConfiguration
//
// The I/O Setup model, in the Pro Tools sense (Setup -> I/O): three
// lists of named paths - inputs, outputs and internal buses. Tracks
// choose these named paths as their input / output; each input and
// output path maps to a physical channel of the audio device, while
// buses are purely internal and have no device channel.
//
//   - Path::deviceChannel is the FIRST device channel (0-based). A
//     stereo path uses deviceChannel and deviceChannel + 1.
//   - Names must be unique within their own list (an input and an
//     output may share a name).
//   - Inactive paths stay in the list but are hidden from routing,
//     exactly like unticking a path in Pro Tools' I/O Setup.
//
// The model is UI-free and fully testable. It persists as an XML
// document (a JUCE ValueTree written through createXml), the same
// pattern ProjectManager uses for projects. The default setup lives
// at <user documents>/FusionDAW/IOSetup.xml.
//
// NOTE: the audio path consumes this model through IOPathResolver
// (Audio Engine pass): AudioEngine resolves the active input paths
// into its recording capture mapping and the main output path into
// its playback routing. Per-track path-name assignment remains a
// later step (it rides on the multitrack recorder).
//==============================================================================

class IOConfiguration
{
public:
    enum class PathFormat
    {
        Mono,
        Stereo
    };

    enum class PathList
    {
        Inputs,
        Outputs,
        Buses
    };

    struct Path
    {
        juce::String name;
        PathFormat format = PathFormat::Stereo;

        // First device channel, 0-based. Stereo uses this channel
        // and the next one. Meaningless for buses (kept at -1).
        int deviceChannel = 0;

        bool active = true;

        bool isStereo() const { return format == PathFormat::Stereo; }
    };

    IOConfiguration();

    //==========================================================================
    // Defaults

    // Restores the factory setup documented in resetToDefaults().
    void resetToDefaults();

    // Restores just one list to its factory paths.
    void resetListToDefaults(PathList list);

    //==========================================================================
    // Read access (paths are returned by value; lists are small)

    int getNumInputs() const;
    int getNumOutputs() const;
    int getNumBuses() const;

    Path getInput(int index) const;
    Path getOutput(int index) const;
    Path getBus(int index) const;

    // Index of the named path in its list, or -1 when absent.
    int findInputIndex(const juce::String& name) const;
    int findOutputIndex(const juce::String& name) const;
    int findBusIndex(const juce::String& name) const;

    //==========================================================================
    // Editing. Every method validates and returns false without
    // changing anything when the edit is not legal (bad index, empty
    // or duplicate name, negative device channel).

    bool addInput(const Path& path);
    bool addOutput(const Path& path);
    bool addBus(const Path& path);

    bool removeInput(int index);
    bool removeOutput(int index);
    bool removeBus(int index);

    bool renameInput(int index, const juce::String& newName);
    bool renameOutput(int index, const juce::String& newName);
    bool renameBus(int index, const juce::String& newName);

    bool setInputFormat(int index, PathFormat format);
    bool setOutputFormat(int index, PathFormat format);
    bool setBusFormat(int index, PathFormat format);

    bool setInputChannel(int index, int deviceChannel);
    bool setOutputChannel(int index, int deviceChannel);
    // Buses have no device channel; provided for symmetry, the value
    // is stored but never used for routing.
    bool setBusChannel(int index, int deviceChannel);

    bool setInputActive(int index, bool active);
    bool setOutputActive(int index, bool active);
    bool setBusActive(int index, bool active);

    //==========================================================================
    // Persistence

    juce::ValueTree toValueTree() const;
    bool fromValueTree(const juce::ValueTree& tree);

    bool saveToFile(const juce::File& destination) const;
    bool loadFromFile(const juce::File& source);

    // <user documents>/FusionDAW/IOSetup.xml - the setup the app
    // loads at startup and the dialog writes back on every edit.
    static juce::File getDefaultIOSetupFile();

    juce::String getLastError() const;

    //==========================================================================

    static juce::String formatToString(PathFormat format);
    static PathFormat formatFromString(const juce::String& text);

private:
    std::vector<Path> inputs;
    std::vector<Path> outputs;
    std::vector<Path> buses;

    juce::String lastError;

    std::vector<Path>& listFor(PathList list);
    const std::vector<Path>& listFor(PathList list) const;

    static bool isValidIndex(const std::vector<Path>& list, int index);
    static int findIndex(const std::vector<Path>& list,
                         const juce::String& name);
    static bool validateNewPath(const std::vector<Path>& list,
                                const Path& path,
                                bool deviceList);

    bool addPath(PathList list, const Path& path);
    bool removePath(PathList list, int index);
    bool renamePath(PathList list, int index, const juce::String& newName);
    bool setPathFormat(PathList list, int index, PathFormat format);
    bool setPathChannel(PathList list, int index, int deviceChannel);
    bool setPathActive(PathList list, int index, bool active);
};
