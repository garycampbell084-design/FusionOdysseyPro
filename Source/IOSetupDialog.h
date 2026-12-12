#pragma once

#include <JuceHeader.h>
#include <vector>

#include "IOConfiguration.h"

//==============================================================================
// FusionDAW - IOSetupDialog
//
// The I/O Setup window, following Pro Tools' Setup -> I/O: a tabbed
// window (Input / Output / Bus) where each tab lists the named paths
// of one IOConfiguration list. Path names are edited in place, the
// format (mono / stereo) and the device channel are set per path,
// and a path can be switched inactive without deleting it.
//
// Edits apply to the IOConfiguration immediately. The dialog also
// saves the setup to IOConfiguration::getDefaultIOSetupFile() after
// every change, so what is set here is what the app loads next time.
//==============================================================================

//==============================================================================
// One tab of the I/O Setup window: the editable path list for a
// single IOConfiguration list (inputs, outputs or buses).
//==============================================================================

class IOPathListPanel : public juce::Component
{
public:
    IOPathListPanel(IOConfiguration& config,
                    IOConfiguration::PathList list);
    ~IOPathListPanel() override;

    void resized() override;

    // Rebuilds the rows from the model (after add / remove / reset).
    void refresh();

    // Fired after any edit that changed the model.
    std::function<void()> onChange;

private:
    IOConfiguration& ioConfig;
    IOConfiguration::PathList listKind;

    bool rebuilding = false;

    juce::Label nameHeader;
    juce::Label formatHeader;
    juce::Label channelHeader;
    juce::Label activeHeader;

    juce::Viewport viewport;
    juce::Component rowsHolder;
    std::vector<std::unique_ptr<juce::Component>> rows;

    juce::TextButton addButton { "ADD PATH" };
    juce::TextButton defaultButton { "DEFAULT" };

    // Typed access to whichever list this panel edits.
    int getNumPaths() const;
    IOConfiguration::Path getPath(int index) const;
    bool addPath(const IOConfiguration::Path& path);
    bool removePath(int index);
    bool renamePath(int index, const juce::String& newName);
    bool setPathFormat(int index, IOConfiguration::PathFormat format);
    bool setPathChannel(int index, int deviceChannel);
    bool setPathActive(int index, bool active);

    void notifyChanged();
    void refreshSoon();

    // In-place editor commits: apply the edit to the model, or
    // restore the model's value in the editor when it is rejected.
    void applyNameEdit(int index);
    void applyChannelEdit(int index);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IOPathListPanel)
};

//==============================================================================

class IOSetupDialog : public juce::Component
{
public:
    explicit IOSetupDialog(IOConfiguration& config);

    void resized() override;

    // Opens the I/O Setup in a modeless dialog window, the same
    // pattern MainComponent uses for the audio device settings.
    static void showIOSetupDialog(IOConfiguration& config);

private:
    IOConfiguration& ioConfig;

    IOPathListPanel inputPanel;
    IOPathListPanel outputPanel;
    IOPathListPanel busPanel;

    juce::TabbedComponent tabs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IOSetupDialog)
};
