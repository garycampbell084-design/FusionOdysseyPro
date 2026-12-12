#include "IOSetupDialog.h"

namespace
{
    constexpr int ioRowHeight = 36;
    constexpr int scrollBarAllowance = 12;

    constexpr int deleteColumnWidth = 34;
    constexpr int activeColumnWidth = 78;
    constexpr int channelColumnWidth = 74;
    constexpr int formatColumnWidth = 100;

    // Column layout shared by the header strip and every row, so the
    // headings line up with the controls under them. The name column
    // takes whatever width the fixed right-hand columns leave.
    struct IOColumns
    {
        juce::Rectangle<int> name;
        juce::Rectangle<int> format;
        juce::Rectangle<int> channel;
        juce::Rectangle<int> active;
        juce::Rectangle<int> remove;
    };

    IOColumns layoutIOColumns(int width, int height)
    {
        IOColumns columns;

        columns.remove = { width - deleteColumnWidth, 0,
                           deleteColumnWidth, height };
        columns.active = { columns.remove.getX() - activeColumnWidth, 0,
                           activeColumnWidth, height };
        columns.channel = { columns.active.getX() - channelColumnWidth, 0,
                            channelColumnWidth, height };
        columns.format = { columns.channel.getX() - formatColumnWidth, 0,
                           formatColumnWidth, height };
        columns.name = { 0, 0, columns.format.getX(), height };

        return columns;
    }

    //==========================================================================
    // One editable path row. The panel wires the callbacks; the
    // destructor clears them first so a focus-lost notification fired
    // while the row is being torn down can never reach a half-dead
    // editor.
    class IOPathRow : public juce::Component
    {
    public:
        ~IOPathRow() override
        {
            nameEditor.onReturnKey = nullptr;
            nameEditor.onEscapeKey = nullptr;
            nameEditor.onFocusLost = nullptr;
            channelEditor.onReturnKey = nullptr;
            channelEditor.onEscapeKey = nullptr;
            channelEditor.onFocusLost = nullptr;
            formatBox.onChange = nullptr;
            activeToggle.onClick = nullptr;
            deleteButton.onClick = nullptr;
        }

        void resized() override
        {
            const auto columns = layoutIOColumns(getWidth(), getHeight());

            nameEditor.setBounds(columns.name.reduced(2, 4));
            formatBox.setBounds(columns.format.reduced(2, 4));
            channelEditor.setBounds(columns.channel.reduced(2, 4));
            channelLabel.setBounds(columns.channel.reduced(2, 4));
            activeToggle.setBounds(columns.active.reduced(2, 4));
            deleteButton.setBounds(columns.remove.reduced(2, 4));
        }

        juce::TextEditor nameEditor;
        juce::ComboBox formatBox;
        juce::TextEditor channelEditor;
        juce::Label channelLabel;
        juce::ToggleButton activeToggle;
        juce::TextButton deleteButton { "X" };
    };
}

//==============================================================================
// IOPathListPanel
//==============================================================================

IOPathListPanel::IOPathListPanel(IOConfiguration& config,
                                 IOConfiguration::PathList list)
    : ioConfig(config), listKind(list)
{
    const bool deviceList = list != IOConfiguration::PathList::Buses;

    nameHeader.setText("NAME", juce::dontSendNotification);
    formatHeader.setText("FORMAT", juce::dontSendNotification);
    channelHeader.setText(deviceList ? "CHANNEL" : "",
                          juce::dontSendNotification);
    activeHeader.setText("ACTIVE", juce::dontSendNotification);

    for (auto* header : { &nameHeader, &formatHeader,
                          &channelHeader, &activeHeader })
    {
        header->setFont(juce::Font(12.0f, juce::Font::bold));
        header->setColour(juce::Label::textColourId,
                          juce::Colours::lightgrey);
        addAndMakeVisible(header);
    }

    viewport.setViewedComponent(&rowsHolder, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    addButton.onClick = [this]()
    {
        juce::String prefix = "Bus ";

        if (listKind == IOConfiguration::PathList::Inputs)
            prefix = "In ";
        else if (listKind == IOConfiguration::PathList::Outputs)
            prefix = "Out ";

        int number = 1;

        while (true)
        {
            const juce::String candidate =
                prefix + juce::String(number);

            bool taken = false;

            for (int i = 0; i < getNumPaths(); ++i)
                if (getPath(i).name == candidate)
                    taken = true;

            if (!taken)
            {
                IOConfiguration::Path path;
                path.name = candidate;
                path.format = IOConfiguration::PathFormat::Stereo;
                path.deviceChannel =
                    listKind == IOConfiguration::PathList::Buses
                        ? -1
                        : 0;
                path.active = true;

                if (addPath(path))
                {
                    notifyChanged();
                    refreshSoon();
                }

                return;
            }

            ++number;
        }
    };

    defaultButton.onClick = [this]()
    {
        ioConfig.resetListToDefaults(listKind);
        notifyChanged();
        refreshSoon();
    };

    addAndMakeVisible(addButton);
    addAndMakeVisible(defaultButton);

    refresh();
}

IOPathListPanel::~IOPathListPanel() = default;

void IOPathListPanel::resized()
{
    auto area = getLocalBounds();

    auto buttonBar = area.removeFromBottom(40);
    addButton.setBounds(buttonBar.removeFromLeft(110).reduced(4));
    defaultButton.setBounds(buttonBar.removeFromLeft(110).reduced(4));

    const int contentWidth = getWidth() - scrollBarAllowance;

    auto headerArea = area.removeFromTop(22);
    const auto headerColumns = layoutIOColumns(contentWidth,
                                               headerArea.getHeight());

    nameHeader.setBounds(headerColumns.name.reduced(2, 0));
    formatHeader.setBounds(headerColumns.format.reduced(2, 0));
    channelHeader.setBounds(headerColumns.channel.reduced(2, 0));
    activeHeader.setBounds(headerColumns.active.reduced(2, 0));

    viewport.setBounds(area);
    rowsHolder.setSize(contentWidth,
                       juce::jmax(area.getHeight(),
                                  getNumPaths() * ioRowHeight));

    for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        rows[static_cast<size_t>(i)]->setBounds(
            0, i * ioRowHeight, contentWidth, ioRowHeight);
}

void IOPathListPanel::refresh()
{
    rebuilding = true;
    rows.clear();

    const bool deviceList = listKind != IOConfiguration::PathList::Buses;

    auto getRow = [this](int index) -> IOPathRow*
    {
        if (index < 0 || index >= static_cast<int>(rows.size()))
            return nullptr;

        return static_cast<IOPathRow*>(
            rows[static_cast<size_t>(index)].get());
    };

    for (int i = 0; i < getNumPaths(); ++i)
    {
        const auto path = getPath(i);
        auto row = std::make_unique<IOPathRow>();

        row->nameEditor.setText(path.name, juce::dontSendNotification);
        row->nameEditor.setSelectAllWhenFocused(true);

        row->formatBox.addItem("Mono", 1);
        row->formatBox.addItem("Stereo", 2);
        row->formatBox.setSelectedId(path.isStereo() ? 2 : 1,
                                     juce::dontSendNotification);

        row->channelEditor.setInputRestrictions(3, "0123456789");
        row->channelEditor.setText(
            juce::String(path.deviceChannel + 1),
            juce::dontSendNotification);
        row->channelEditor.setVisible(deviceList);
        row->channelEditor.setTooltip(
            "First device channel, 1-based. A stereo path also "
            "uses the next channel.");

        row->channelLabel.setText("-", juce::dontSendNotification);
        row->channelLabel.setJustificationType(juce::Justification::centred);
        row->channelLabel.setVisible(!deviceList);

        row->activeToggle.setButtonText("Active");
        row->activeToggle.setToggleState(path.active,
                                         juce::dontSendNotification);

        rowsHolder.addAndMakeVisible(row.get());

        //======================================================================
        // Editing callbacks. Each applies to the model straight away;
        // a rejected edit (duplicate or empty name, bad channel)
        // restores the model's value in the editor.

        row->nameEditor.onReturnKey = [this, i]() { applyNameEdit(i); };
        row->nameEditor.onFocusLost = [this, i]() { applyNameEdit(i); };
        row->nameEditor.onEscapeKey = [this, i, getRow]()
        {
            if (rebuilding)
                return;

            if (auto* r = getRow(i))
                r->nameEditor.setText(getPath(i).name,
                                      juce::dontSendNotification);
        };

        row->formatBox.onChange = [this, i, getRow]()
        {
            if (rebuilding)
                return;

            auto* r = getRow(i);

            if (r == nullptr)
                return;

            const auto format =
                r->formatBox.getSelectedId() == 2
                    ? IOConfiguration::PathFormat::Stereo
                    : IOConfiguration::PathFormat::Mono;

            if (setPathFormat(i, format))
                notifyChanged();
        };

        row->channelEditor.onReturnKey = [this, i]() { applyChannelEdit(i); };
        row->channelEditor.onFocusLost = [this, i]()
        {
            applyChannelEdit(i);
        };
        row->channelEditor.onEscapeKey = [this, i, getRow]()
        {
            if (rebuilding)
                return;

            if (auto* r = getRow(i))
                r->channelEditor.setText(
                    juce::String(getPath(i).deviceChannel + 1),
                    juce::dontSendNotification);
        };

        row->activeToggle.onClick = [this, i, getRow]()
        {
            if (rebuilding)
                return;

            auto* r = getRow(i);

            if (r == nullptr)
                return;

            if (setPathActive(i, r->activeToggle.getToggleState()))
                notifyChanged();
        };

        row->deleteButton.onClick = [this, i]()
        {
            if (rebuilding)
                return;

            if (removePath(i))
            {
                notifyChanged();
                refreshSoon();
            }
        };

        rows.push_back(std::move(row));
    }

    rebuilding = false;
    resized();
}

//==============================================================================
// Model access helpers
//==============================================================================

int IOPathListPanel::getNumPaths() const
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.getNumInputs();
        case IOConfiguration::PathList::Outputs:
            return ioConfig.getNumOutputs();
        case IOConfiguration::PathList::Buses:
            return ioConfig.getNumBuses();
    }

    return 0;
}

IOConfiguration::Path IOPathListPanel::getPath(int index) const
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.getInput(index);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.getOutput(index);
        case IOConfiguration::PathList::Buses:
            return ioConfig.getBus(index);
    }

    return {};
}

bool IOPathListPanel::addPath(const IOConfiguration::Path& path)
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.addInput(path);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.addOutput(path);
        case IOConfiguration::PathList::Buses:
            return ioConfig.addBus(path);
    }

    return false;
}

bool IOPathListPanel::removePath(int index)
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.removeInput(index);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.removeOutput(index);
        case IOConfiguration::PathList::Buses:
            return ioConfig.removeBus(index);
    }

    return false;
}

bool IOPathListPanel::renamePath(int index, const juce::String& newName)
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.renameInput(index, newName);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.renameOutput(index, newName);
        case IOConfiguration::PathList::Buses:
            return ioConfig.renameBus(index, newName);
    }

    return false;
}

bool IOPathListPanel::setPathFormat(int index,
                                    IOConfiguration::PathFormat format)
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.setInputFormat(index, format);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.setOutputFormat(index, format);
        case IOConfiguration::PathList::Buses:
            return ioConfig.setBusFormat(index, format);
    }

    return false;
}

bool IOPathListPanel::setPathChannel(int index, int deviceChannel)
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.setInputChannel(index, deviceChannel);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.setOutputChannel(index, deviceChannel);
        case IOConfiguration::PathList::Buses:
            return ioConfig.setBusChannel(index, deviceChannel);
    }

    return false;
}

bool IOPathListPanel::setPathActive(int index, bool active)
{
    switch (listKind)
    {
        case IOConfiguration::PathList::Inputs:
            return ioConfig.setInputActive(index, active);
        case IOConfiguration::PathList::Outputs:
            return ioConfig.setOutputActive(index, active);
        case IOConfiguration::PathList::Buses:
            return ioConfig.setBusActive(index, active);
    }

    return false;
}

void IOPathListPanel::notifyChanged()
{
    if (onChange != nullptr)
        onChange();
}

void IOPathListPanel::applyNameEdit(int index)
{
    if (rebuilding)
        return;

    if (index < 0 || index >= static_cast<int>(rows.size()))
        return;

    auto* row = static_cast<IOPathRow*>(
        rows[static_cast<size_t>(index)].get());

    const auto text = row->nameEditor.getText();

    if (text == getPath(index).name)
        return;

    if (renamePath(index, text))
        notifyChanged();
    else
        row->nameEditor.setText(getPath(index).name,
                                juce::dontSendNotification);
}

void IOPathListPanel::applyChannelEdit(int index)
{
    if (rebuilding)
        return;

    if (index < 0 || index >= static_cast<int>(rows.size()))
        return;

    auto* row = static_cast<IOPathRow*>(
        rows[static_cast<size_t>(index)].get());

    // The editor shows the 1-based channel; the model stores the
    // 0-based first channel.
    const int displayed = row->channelEditor.getText().getIntValue();

    if (displayed >= 1 && setPathChannel(index, displayed - 1))
        notifyChanged();
    else
        row->channelEditor.setText(
            juce::String(getPath(index).deviceChannel + 1),
            juce::dontSendNotification);
}

void IOPathListPanel::refreshSoon()
{
    // Structural changes (add / remove / reset) rebuild the rows.
    // Doing it from inside a row's own button callback would delete
    // the button mid-click, so the rebuild is deferred to the next
    // message-loop turn and guarded by a SafePointer.
    juce::Component::SafePointer<IOPathListPanel> safeThis(this);

    juce::MessageManager::callAsync(
        [safeThis]()
        {
            if (safeThis != nullptr)
                safeThis->refresh();
        });
}

//==============================================================================
// IOSetupDialog
//==============================================================================

IOSetupDialog::IOSetupDialog(IOConfiguration& config)
    : ioConfig(config),
      inputPanel(config, IOConfiguration::PathList::Inputs),
      outputPanel(config, IOConfiguration::PathList::Outputs),
      busPanel(config, IOConfiguration::PathList::Buses),
      tabs(juce::TabbedButtonBar::TabsAtTop)
{
    const auto tabColour = juce::Colour(35, 38, 46);

    tabs.addTab("Input", tabColour, &inputPanel, false);
    tabs.addTab("Output", tabColour, &outputPanel, false);
    tabs.addTab("Bus", tabColour, &busPanel, false);

    addAndMakeVisible(tabs);

    // Every edit is written straight back to the default setup file,
    // so the dialog never needs a separate save step.
    auto saveSetup = [this]()
    {
        ioConfig.saveToFile(IOConfiguration::getDefaultIOSetupFile());
    };

    inputPanel.onChange = saveSetup;
    outputPanel.onChange = saveSetup;
    busPanel.onChange = saveSetup;

    setSize(760, 520);
}

void IOSetupDialog::resized()
{
    tabs.setBounds(getLocalBounds());
}

void IOSetupDialog::showIOSetupDialog(IOConfiguration& config)
{
    juce::DialogWindow::LaunchOptions options;

    options.content.setOwned(new IOSetupDialog(config));

    options.dialogTitle = "FusionOdysseyPro I/O Setup";

    options.dialogBackgroundColour = juce::Colour(35, 38, 46);

    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;

    options.launchAsync();
}
