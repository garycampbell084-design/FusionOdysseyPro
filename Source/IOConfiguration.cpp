#include "IOConfiguration.h"

namespace
{
    const juce::Identifier ioSetupType("FusionIOSetup");
    const juce::Identifier inputsType("Inputs");
    const juce::Identifier outputsType("Outputs");
    const juce::Identifier busesType("Buses");
    const juce::Identifier pathType("Path");

    juce::ValueTree pathsToTree(const juce::Identifier& type,
                                const std::vector<IOConfiguration::Path>& paths)
    {
        juce::ValueTree tree(type);

        for (const auto& path : paths)
        {
            juce::ValueTree child(pathType);
            child.setProperty("name", path.name, nullptr);
            child.setProperty("format",
                              IOConfiguration::formatToString(path.format),
                              nullptr);
            child.setProperty("channel", path.deviceChannel, nullptr);
            child.setProperty("active", path.active, nullptr);
            tree.appendChild(child, nullptr);
        }

        return tree;
    }

    bool pathsFromTree(const juce::ValueTree& tree,
                       std::vector<IOConfiguration::Path>& paths)
    {
        std::vector<IOConfiguration::Path> loaded;

        for (int i = 0; i < tree.getNumChildren(); ++i)
        {
            const auto child = tree.getChild(i);

            if (!child.hasType(pathType))
                continue;

            IOConfiguration::Path path;
            path.name = child.getProperty("name").toString();
            path.format = IOConfiguration::formatFromString(
                child.getProperty("format").toString());
            path.deviceChannel =
                static_cast<int>(child.getProperty("channel"));
            path.active =
                static_cast<bool>(child.getProperty("active"));

            // A file with a duplicate or empty name is corrupt;
            // refuse the whole section rather than guess.
            if (path.name.trim().isEmpty())
                return false;

            for (const auto& existing : loaded)
                if (existing.name == path.name)
                    return false;

            loaded.push_back(path);
        }

        paths = loaded;
        return true;
    }
}

//==============================================================================

IOConfiguration::IOConfiguration()
{
    resetToDefaults();
}

//==============================================================================
// Defaults
//
// A typical small interface: one stereo input pair with its two mono
// legs, one stereo output pair (also named as the main out, the way
// Pro Tools labels the monitor path), and two stereo buses.
//==============================================================================

void IOConfiguration::resetToDefaults()
{
    resetListToDefaults(PathList::Inputs);
    resetListToDefaults(PathList::Outputs);
    resetListToDefaults(PathList::Buses);
}

void IOConfiguration::resetListToDefaults(PathList list)
{
    auto& target = listFor(list);
    target.clear();

    switch (list)
    {
        case PathList::Inputs:
            target.push_back({ "In 1-2", PathFormat::Stereo, 0, true });
            target.push_back({ "In 1",   PathFormat::Mono,   0, true });
            target.push_back({ "In 2",   PathFormat::Mono,   1, true });
            break;

        case PathList::Outputs:
            target.push_back({ "Out 1-2",  PathFormat::Stereo, 0, true });
            target.push_back({ "Main Out", PathFormat::Stereo, 0, true });
            break;

        case PathList::Buses:
            target.push_back({ "Bus 1-2", PathFormat::Stereo, -1, true });
            target.push_back({ "Bus 3-4", PathFormat::Stereo, -1, true });
            break;
    }
}

//==============================================================================
// Read access
//==============================================================================

int IOConfiguration::getNumInputs() const
{
    return static_cast<int>(inputs.size());
}

int IOConfiguration::getNumOutputs() const
{
    return static_cast<int>(outputs.size());
}

int IOConfiguration::getNumBuses() const
{
    return static_cast<int>(buses.size());
}

IOConfiguration::Path IOConfiguration::getInput(int index) const
{
    return isValidIndex(inputs, index) ? inputs[static_cast<size_t>(index)]
                                       : Path();
}

IOConfiguration::Path IOConfiguration::getOutput(int index) const
{
    return isValidIndex(outputs, index) ? outputs[static_cast<size_t>(index)]
                                        : Path();
}

IOConfiguration::Path IOConfiguration::getBus(int index) const
{
    return isValidIndex(buses, index) ? buses[static_cast<size_t>(index)]
                                      : Path();
}

int IOConfiguration::findInputIndex(const juce::String& name) const
{
    return findIndex(inputs, name);
}

int IOConfiguration::findOutputIndex(const juce::String& name) const
{
    return findIndex(outputs, name);
}

int IOConfiguration::findBusIndex(const juce::String& name) const
{
    return findIndex(buses, name);
}

//==============================================================================
// Editing
//==============================================================================

bool IOConfiguration::addInput(const Path& path)
{
    return addPath(PathList::Inputs, path);
}

bool IOConfiguration::addOutput(const Path& path)
{
    return addPath(PathList::Outputs, path);
}

bool IOConfiguration::addBus(const Path& path)
{
    return addPath(PathList::Buses, path);
}

bool IOConfiguration::removeInput(int index)
{
    return removePath(PathList::Inputs, index);
}

bool IOConfiguration::removeOutput(int index)
{
    return removePath(PathList::Outputs, index);
}

bool IOConfiguration::removeBus(int index)
{
    return removePath(PathList::Buses, index);
}

bool IOConfiguration::renameInput(int index, const juce::String& newName)
{
    return renamePath(PathList::Inputs, index, newName);
}

bool IOConfiguration::renameOutput(int index, const juce::String& newName)
{
    return renamePath(PathList::Outputs, index, newName);
}

bool IOConfiguration::renameBus(int index, const juce::String& newName)
{
    return renamePath(PathList::Buses, index, newName);
}

bool IOConfiguration::setInputFormat(int index, PathFormat format)
{
    return setPathFormat(PathList::Inputs, index, format);
}

bool IOConfiguration::setOutputFormat(int index, PathFormat format)
{
    return setPathFormat(PathList::Outputs, index, format);
}

bool IOConfiguration::setBusFormat(int index, PathFormat format)
{
    return setPathFormat(PathList::Buses, index, format);
}

bool IOConfiguration::setInputChannel(int index, int deviceChannel)
{
    return setPathChannel(PathList::Inputs, index, deviceChannel);
}

bool IOConfiguration::setOutputChannel(int index, int deviceChannel)
{
    return setPathChannel(PathList::Outputs, index, deviceChannel);
}

bool IOConfiguration::setBusChannel(int index, int deviceChannel)
{
    return setPathChannel(PathList::Buses, index, deviceChannel);
}

bool IOConfiguration::setInputActive(int index, bool active)
{
    return setPathActive(PathList::Inputs, index, active);
}

bool IOConfiguration::setOutputActive(int index, bool active)
{
    return setPathActive(PathList::Outputs, index, active);
}

bool IOConfiguration::setBusActive(int index, bool active)
{
    return setPathActive(PathList::Buses, index, active);
}

//==============================================================================
// Persistence
//==============================================================================

juce::ValueTree IOConfiguration::toValueTree() const
{
    juce::ValueTree tree(ioSetupType);
    tree.setProperty("version", 1, nullptr);
    tree.appendChild(pathsToTree(inputsType, inputs), nullptr);
    tree.appendChild(pathsToTree(outputsType, outputs), nullptr);
    tree.appendChild(pathsToTree(busesType, buses), nullptr);
    return tree;
}

bool IOConfiguration::fromValueTree(const juce::ValueTree& tree)
{
    lastError.clear();

    if (!tree.hasType(ioSetupType))
    {
        lastError = "The file is not a FusionOdysseyPro I/O setup.";
        return false;
    }

    // Parse into copies first so a corrupt section cannot leave the
    // live setup half-loaded.
    auto newInputs = inputs;
    auto newOutputs = outputs;
    auto newBuses = buses;

    const auto inputsTree = tree.getChildWithName(inputsType);
    if (inputsTree.isValid() && !pathsFromTree(inputsTree, newInputs))
    {
        lastError = "The input path list is invalid.";
        return false;
    }

    const auto outputsTree = tree.getChildWithName(outputsType);
    if (outputsTree.isValid() && !pathsFromTree(outputsTree, newOutputs))
    {
        lastError = "The output path list is invalid.";
        return false;
    }

    const auto busesTree = tree.getChildWithName(busesType);
    if (busesTree.isValid() && !pathsFromTree(busesTree, newBuses))
    {
        lastError = "The bus path list is invalid.";
        return false;
    }

    inputs = newInputs;
    outputs = newOutputs;
    buses = newBuses;
    return true;
}

bool IOConfiguration::saveToFile(const juce::File& destination) const
{
    if (destination == juce::File())
        return false;

    auto xml = toValueTree().createXml();

    if (xml == nullptr)
        return false;

    destination.getParentDirectory().createDirectory();

    return xml->writeTo(destination);
}

bool IOConfiguration::loadFromFile(const juce::File& source)
{
    lastError.clear();

    if (!source.existsAsFile())
    {
        lastError = "I/O setup file does not exist: "
                    + source.getFullPathName();
        return false;
    }

    auto xml = juce::XmlDocument::parse(source);

    if (xml == nullptr)
    {
        lastError = "The I/O setup file is not valid XML.";
        return false;
    }

    return fromValueTree(juce::ValueTree::fromXml(*xml));
}

juce::File IOConfiguration::getDefaultIOSetupFile()
{
    return juce::File::getSpecialLocation(
               juce::File::userDocumentsDirectory)
        .getChildFile("FusionDAW")
        .getChildFile("IOSetup.xml");
}

juce::String IOConfiguration::getLastError() const
{
    return lastError;
}

//==============================================================================

juce::String IOConfiguration::formatToString(PathFormat format)
{
    switch (format)
    {
        case PathFormat::Mono:   return "mono";
        case PathFormat::Stereo: return "stereo";
    }

    return {};
}

IOConfiguration::PathFormat IOConfiguration::formatFromString(
    const juce::String& text)
{
    return text.equalsIgnoreCase("mono") ? PathFormat::Mono
                                         : PathFormat::Stereo;
}

//==============================================================================
// Helpers
//==============================================================================

std::vector<IOConfiguration::Path>& IOConfiguration::listFor(PathList list)
{
    switch (list)
    {
        case PathList::Inputs:  return inputs;
        case PathList::Outputs: return outputs;
        case PathList::Buses:   return buses;
    }

    return inputs;
}

const std::vector<IOConfiguration::Path>& IOConfiguration::listFor(
    PathList list) const
{
    switch (list)
    {
        case PathList::Inputs:  return inputs;
        case PathList::Outputs: return outputs;
        case PathList::Buses:   return buses;
    }

    return inputs;
}

bool IOConfiguration::isValidIndex(const std::vector<Path>& list, int index)
{
    return index >= 0 && index < static_cast<int>(list.size());
}

int IOConfiguration::findIndex(const std::vector<Path>& list,
                               const juce::String& name)
{
    for (int i = 0; i < static_cast<int>(list.size()); ++i)
        if (list[static_cast<size_t>(i)].name == name)
            return i;

    return -1;
}

bool IOConfiguration::validateNewPath(const std::vector<Path>& list,
                                      const Path& path,
                                      bool deviceList)
{
    if (path.name.trim().isEmpty())
        return false;

    if (findIndex(list, path.name) >= 0)
        return false;

    if (deviceList && path.deviceChannel < 0)
        return false;

    return true;
}

bool IOConfiguration::addPath(PathList list, const Path& path)
{
    auto& target = listFor(list);

    if (!validateNewPath(target, path, list != PathList::Buses))
        return false;

    target.push_back(path);
    return true;
}

bool IOConfiguration::removePath(PathList list, int index)
{
    auto& target = listFor(list);

    if (!isValidIndex(target, index))
        return false;

    target.erase(target.begin() + index);
    return true;
}

bool IOConfiguration::renamePath(PathList list, int index,
                                 const juce::String& newName)
{
    auto& target = listFor(list);

    if (!isValidIndex(target, index) || newName.trim().isEmpty())
        return false;

    const int existing = findIndex(target, newName);

    if (existing >= 0 && existing != index)
        return false;

    target[static_cast<size_t>(index)].name = newName;
    return true;
}

bool IOConfiguration::setPathFormat(PathList list, int index,
                                    PathFormat format)
{
    auto& target = listFor(list);

    if (!isValidIndex(target, index))
        return false;

    target[static_cast<size_t>(index)].format = format;
    return true;
}

bool IOConfiguration::setPathChannel(PathList list, int index,
                                     int deviceChannel)
{
    auto& target = listFor(list);

    if (!isValidIndex(target, index))
        return false;

    if (list != PathList::Buses && deviceChannel < 0)
        return false;

    target[static_cast<size_t>(index)].deviceChannel = deviceChannel;
    return true;
}

bool IOConfiguration::setPathActive(PathList list, int index, bool active)
{
    auto& target = listFor(list);

    if (!isValidIndex(target, index))
        return false;

    target[static_cast<size_t>(index)].active = active;
    return true;
}
