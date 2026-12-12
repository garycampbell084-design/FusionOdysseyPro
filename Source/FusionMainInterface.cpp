#include "FusionMainInterface.h"

#include "IOSetupDialog.h"

#include <cmath>

//==============================================================================
// MixerStrip - bound to a ProfessionalMixer channel (the live one)
//==============================================================================

FusionMainInterface::MixerStrip::MixerStrip(
    ProfessionalMixer& mixer,
    int channelIndex)
    : professionalMixer(mixer),
      channel(channelIndex)
{
    insertsLabel.setText(
        "INSERTS A-E", juce::dontSendNotification);
    insertsLabel.setJustificationType(
        juce::Justification::centred);
    insertsLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xff9a9a9a));
    addAndMakeVisible(insertsLabel);

    // Insert slots are real now: they read the channel's
    // EffectsEngine insert chain in the session's
    // ProfessionalMixer (see refreshInsertSlots()).
    for (auto* slot : { &insertSlot1, &insertSlot2 })
    {
        slot->setText("Empty", juce::dontSendNotification);
        slot->setJustificationType(juce::Justification::centred);
        slot->setColour(
            juce::Label::textColourId, juce::Colour(0xff777777));
        addAndMakeVisible(*slot);
    }

    sendsLabel.setText("SENDS A-E", juce::dontSendNotification);
    sendsLabel.setJustificationType(
        juce::Justification::centred);
    sendsLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xff9a9a9a));
    addAndMakeVisible(sendsLabel);

    // Send slots drive the mixer's routing-layer sends - the
    // post-fader sends ProfessionalMixer actually sums into its
    // bus returns (MixerEngine's own send knobs are deliberately
    // not the sounding ones; see ProfessionalMixer's header).
    const std::array<std::pair<juce::Slider*, int>, 2> sends {{
        { &sendSlider1, 0 },
        { &sendSlider2, 1 }
    }};

    for (const auto& send : sends)
    {
        auto* slider = send.first;
        const int bus = send.second;

        slider->setSliderStyle(juce::Slider::LinearHorizontal);
        slider->setRange(0.0, 2.0, 0.01);
        slider->setValue(
            professionalMixer.getSendLevel(channel, bus),
            juce::dontSendNotification
        );
        slider->setTextBoxStyle(
            juce::Slider::NoTextBox, true, 0, 0);
        slider->onValueChange = [this, slider, bus]
        {
            professionalMixer.setSendLevel(
                channel, bus,
                static_cast<float>(slider->getValue()));
        };
        addAndMakeVisible(*slider);
    }

    // I/O readout pill (its light-grey pill is painted in
    // paint()): the channel's real output-bus assignment from
    // the engine - "MAIN" for the direct master path.
    {
        const int outputBus = professionalMixer.getMixerEngine()
                                  .getTrackOutputBus(channel);

        ioLabel.setText(
            outputBus < 0
                ? juce::String("OUT: MAIN")
                : "OUT: BUS " + juce::String(outputBus + 1),
            juce::dontSendNotification);
    }
    ioLabel.setJustificationType(juce::Justification::centred);
    ioLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xff1a1a1a));
    addAndMakeVisible(ioLabel);

    panSlider.setSliderStyle(juce::Slider::RotaryHorizontalDrag);
    panSlider.setRange(-1.0, 1.0, 0.01);
    panSlider.setValue(
        professionalMixer.getChannelPan(channel),
        juce::dontSendNotification
    );
    panSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow, false, 44, 12);
    // Green-on-black numeric readout, Pro Tools style.
    panSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xff4ade4a));
    panSlider.setColour(
        juce::Slider::textBoxBackgroundColourId,
        juce::Colours::black);
    panSlider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colour(0xff333333));
    panSlider.onValueChange = [this]
    {
        professionalMixer.setChannelPan(
            channel,
            static_cast<float>(panSlider.getValue())
        );
    };
    addAndMakeVisible(panSlider);

    muteButton.setButtonText("M");
    muteButton.setClickingTogglesState(true);
    muteButton.setToggleState(
        professionalMixer.isChannelMuted(channel),
        juce::dontSendNotification);
    muteButton.onClick = [this]
    {
        professionalMixer.setChannelMuted(
            channel, muteButton.getToggleState());
    };
    addAndMakeVisible(muteButton);

    soloButton.setButtonText("S");
    soloButton.setClickingTogglesState(true);
    soloButton.setToggleState(
        professionalMixer.isChannelSolo(channel),
        juce::dontSendNotification);
    soloButton.onClick = [this]
    {
        professionalMixer.setChannelSolo(
            channel, soloButton.getToggleState());
    };
    addAndMakeVisible(soloButton);

    volumeSlider.setSliderStyle(
        juce::Slider::LinearVertical);
    volumeSlider.setRange(0.0, 2.0, 0.01);
    volumeSlider.setValue(
        professionalMixer.getChannelVolume(channel),
        juce::dontSendNotification
    );
    volumeSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow, false, 44, 14);
    // Green-on-black numeric readout, Pro Tools style.
    volumeSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xff4ade4a));
    volumeSlider.setColour(
        juce::Slider::textBoxBackgroundColourId,
        juce::Colours::black);
    volumeSlider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colour(0xff333333));
    volumeSlider.onValueChange = [this]
    {
        professionalMixer.setChannelVolume(
            channel,
            static_cast<float>(volumeSlider.getValue())
        );
    };
    addAndMakeVisible(volumeSlider);

    nameLabel.setText(
        "CH " + juce::String(channelIndex + 1),
        juce::dontSendNotification
    );
    nameLabel.setJustificationType(juce::Justification::centred);
    nameLabel.setColour(
        juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(nameLabel);
}

void FusionMainInterface::MixerStrip::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff2e2e2e));

    g.setColour(juce::Colour(0xff555555));
    g.drawRect(getLocalBounds(), 1);

    // Recessed insert slots behind their (transparent) labels.
    for (const auto* slot : { &insertSlot1, &insertSlot2 })
    {
        g.setColour(juce::Colour(0xff1a1a1a));
        g.fillRect(slot->getBounds());

        g.setColour(juce::Colour(0xff555555));
        g.drawRect(slot->getBounds(), 1);
    }

    // The light-grey I/O pill behind its label.
    g.setColour(juce::Colour(0xff8f8f8f));
    g.fillRect(ioLabel.getBounds());

    // The coloured name plate at the bottom of the strip.
    g.setColour(plateColour);
    g.fillRect(nameLabel.getBounds());
}

void FusionMainInterface::MixerStrip::resized()
{
    auto area = getLocalBounds().reduced(3);

    // Name plate first (bottom), the rest stacks from the top in
    // Pro Tools Mix-window order.
    nameLabel.setBounds(area.removeFromBottom(18));

    insertsLabel.setBounds(area.removeFromTop(13));
    insertSlot1.setBounds(area.removeFromTop(15));
    area.removeFromTop(2);
    insertSlot2.setBounds(area.removeFromTop(15));
    area.removeFromTop(2);

    sendsLabel.setBounds(area.removeFromTop(13));
    sendSlider1.setBounds(area.removeFromTop(12));
    area.removeFromTop(2);
    sendSlider2.setBounds(area.removeFromTop(12));
    area.removeFromTop(2);

    ioLabel.setBounds(area.removeFromTop(12));
    area.removeFromTop(2);

    panSlider.setBounds(area.removeFromTop(42));
    area.removeFromTop(2);

    auto buttons = area.removeFromTop(18);
    muteButton.setBounds(buttons.removeFromLeft(
        buttons.getWidth() / 2 - 2));
    buttons.removeFromLeft(4);
    soloButton.setBounds(buttons);
    area.removeFromTop(2);

    volumeSlider.setBounds(area);
}

void FusionMainInterface::MixerStrip::setStripName(
    const juce::String& name)
{
    nameLabel.setText(name, juce::dontSendNotification);
}

void FusionMainInterface::MixerStrip::setPlateColour(
    juce::Colour colour)
{
    plateColour = colour;
    repaint();
}

void FusionMainInterface::MixerStrip::refreshInsertSlots()
{
    const auto effects =
        professionalMixer.getChannelEffects(channel);

    insertSlot1.setText(
        effects.size() > 0 ? effects[0].name : juce::String("Empty"),
        juce::dontSendNotification);
    insertSlot2.setText(
        effects.size() > 1 ? effects[1].name : juce::String("Empty"),
        juce::dontSendNotification);
}

//==============================================================================
// FusionMainInterface
//==============================================================================

FusionMainInterface::FusionMainInterface()
    : inputMeter(session.getAudioEngine())
{
    setLookAndFeel(&fusionLookAndFeel);
    setWantsKeyboardFocus(true);

    // The session reports everything user-visible to the status
    // line (device state, takes, project saves, load reports).
    session.onStatus = [this](const juce::String& message)
    {
        statusLabel.setText(message, juce::dontSendNotification);
    };

    // Command registry: this window is the command target, and
    // Gary's agreed shortcuts are the registry's key mappings.
    commandManager.registerAllCommandsForTarget(this);
    commandManager.setFirstCommandTarget(this);

    auto* mappings = commandManager.getKeyMappings();
    mappings->addKeyPress(
        CommandIDs::togglePlay,
        juce::KeyPress::createFromDescription("space"));
    mappings->addKeyPress(
        CommandIDs::saveProject,
        juce::KeyPress::createFromDescription("ctrl + s"));
    mappings->addKeyPress(
        CommandIDs::openProject,
        juce::KeyPress::createFromDescription("ctrl + o"));
    mappings->addKeyPress(
        CommandIDs::goToStart,
        juce::KeyPress::createFromDescription("home"));

    // Transport buttons invoke commands, never the session
    // directly, so buttons and keys share one path. Buttons do
    // not take keyboard focus - Space must reach the registry.
    playButton.onClick = [this]
    {
        commandManager.invokeDirectly(CommandIDs::togglePlay, false);
    };
    stopButton.onClick = [this]
    {
        commandManager.invokeDirectly(CommandIDs::stopTransport, false);
    };
    recordButton.onClick = [this]
    {
        commandManager.invokeDirectly(CommandIDs::toggleRecord, false);
    };

    for (auto* button : { &playButton, &stopButton, &recordButton,
                          &addAudioButton, &addMidiButton,
                          &addInstrumentButton, &pluginButton,
                          &ioSetupButton, &settingsButton,
                          &renderButton, &saveButton, &openButton })
    {
        button->setWantsKeyboardFocus(false);
        addAndMakeVisible(*button);
    }

    // Pro Tools counter treatment (Gary's Edit-window reference):
    // a black bar with green LED-style digits showing
    // bars|beats|ticks (see updateTransportReadout()).
    positionLabel.setText(
        "1| 1| 000", juce::dontSendNotification);
    positionLabel.setJustificationType(
        juce::Justification::centred);
    positionLabel.setColour(
        juce::Label::backgroundColourId, juce::Colours::black);
    positionLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xff4ade4a));
    positionLabel.setFont(juce::Font(juce::FontOptions(
        juce::Font::getDefaultMonospacedFontName(),
        17.0f,
        juce::Font::bold)));
    addAndMakeVisible(positionLabel);

    tempoLabel.setText("Tempo", juce::dontSendNotification);
    addAndMakeVisible(tempoLabel);

    tempoSlider.setRange(20.0, 300.0, 0.5);
    tempoSlider.setValue(120.0, juce::dontSendNotification);
    tempoSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight, false, 52, 20);
    tempoSlider.onValueChange = [this]
    {
        const double bpm = tempoSlider.getValue();

        session.setTempo(bpm);
        getArrangementView().setTempo(bpm);
        pianoRoll.setTempo(bpm);
    };
    addAndMakeVisible(tempoSlider);

    // Master volume drives the unified graph's master stage
    // through the session.
    masterVolumeSlider.setRange(0.0, 2.0, 0.01);
    masterVolumeSlider.setValue(1.0, juce::dontSendNotification);
    masterVolumeSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight, false, 40, 20);
    masterVolumeSlider.onValueChange = [this]
    {
        session.setMasterVolume(masterVolumeSlider.getValue());
    };
    addAndMakeVisible(masterVolumeSlider);

    // Toolbar actions.
    addAudioButton.onClick = [this] { session.addAudioTrack(); };
    addMidiButton.onClick = [this] { session.addMidiTrack(); };
    addInstrumentButton.onClick =
        [this] { session.addInstrumentTrack(); };
    pluginButton.onClick = [this] { showPluginBrowser(); };
    ioSetupButton.onClick = [this] { showIOSetup(); };
    settingsButton.onClick = [this] { showAudioSettings(); };
    renderButton.onClick = [this] { chooseRender(); };
    saveButton.onClick = [this]
    {
        commandManager.invokeDirectly(CommandIDs::saveProject, false);
    };
    openButton.onClick = [this]
    {
        commandManager.invokeDirectly(CommandIDs::openProject, false);
    };

    arrangementLabel.setText(
        "ARRANGEMENT", juce::dontSendNotification);
    addAndMakeVisible(arrangementLabel);

    pianoRollLabel.setText(
        "PIANO ROLL", juce::dontSendNotification);
    addAndMakeVisible(pianoRollLabel);

    mixerLabel.setText("MIXER", juce::dontSendNotification);
    addAndMakeVisible(mixerLabel);

    statusLabel.setText(
        "Initializing FusionOdysseyPro...",
        juce::dontSendNotification);
    addAndMakeVisible(statusLabel);

    addAndMakeVisible(inputMeter);

    // The arrangement view IS the session's timeline: recorded
    // takes land on it and the project system persists it.
    addAndMakeVisible(getArrangementView());
    addAndMakeVisible(pianoRoll);

    // The piano roll is the MIDI clip for the instrument
    // channel: every edit reloads its notes into the session's
    // MIDI instrument integration.
    pianoRoll.onNotesChanged = [this] { reloadMidiFromPianoRoll(); };

    static const char* stripNames[numberOfStrips] = {
        "DRUMS", "BASS", "KEYS", "GTR",
        "VOCAL", "SYNTH", "FX", "BUS"
    };

    // Name-plate colours, one per strip identity, in the muted
    // tones of the Pro Tools track-colour language.
    static const juce::Colour plateColours[numberOfStrips] = {
        juce::Colour(0xffa03a30), juce::Colour(0xff2a7a7a),
        juce::Colour(0xff6a4a8a), juce::Colour(0xffa06a2a),
        juce::Colour(0xffa04a6a), juce::Colour(0xff8a3a7a),
        juce::Colour(0xff4a6a8a), juce::Colour(0xff4a7a3a)
    };

    auto& mixer = session.getProfessionalMixer();

    for (int i = 0; i < numberOfStrips; ++i)
    {
        strips[i] = std::make_unique<MixerStrip>(mixer, i);
        strips[i]->setStripName(stripNames[i]);
        strips[i]->setPlateColour(plateColours[i]);
        addAndMakeVisible(*strips[i]);
    }

    getTransport().onPositionChanged = [this](double)
    {
        updateTransportReadout();
    };

    setSize(1100, 640);

    // Bring the session up: device, plugins, project system.
    session.initialize();

    inputMeter.setChannelCount(session.getDeviceInputChannelCount());

    if (session.hasPendingRecovery())
        promptForRecovery();

    startTimerHz(10);
}

FusionMainInterface::~FusionMainInterface()
{
    stopTimer();

    pianoRoll.onNotesChanged = nullptr;

    // The arrangement view belongs to the session, not to this
    // window: detach it before either is destroyed (a parent
    // component deletes the children still attached to it, and
    // the session - declared first - is destroyed last).
    removeChildComponent(&session.getTimelineArrangement());

    setLookAndFeel(nullptr);
}

void FusionMainInterface::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(24, 28, 34));

    // The black counter bar behind the transport row, after the
    // Pro Tools Edit window's counter strip.
    g.setColour(juce::Colours::black);
    g.fillRect(0, 0, getWidth(), 54);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(16.0f, juce::Font::bold));
    g.drawText(
        "FUSION DAW",
        10, 6, 160, 24,
        juce::Justification::centredLeft
    );
}

void FusionMainInterface::resized()
{
    auto area = getLocalBounds().reduced(8);

    // Transport bar.
    auto transportBar = area.removeFromTop(38);
    transportBar.removeFromLeft(160); // title, drawn in paint()

    playButton.setBounds(transportBar.removeFromLeft(58));
    transportBar.removeFromLeft(6);
    stopButton.setBounds(transportBar.removeFromLeft(58));
    transportBar.removeFromLeft(6);
    recordButton.setBounds(transportBar.removeFromLeft(58));
    transportBar.removeFromLeft(12);
    positionLabel.setBounds(transportBar.removeFromLeft(120));
    transportBar.removeFromLeft(12);
    tempoLabel.setBounds(transportBar.removeFromLeft(44));
    tempoSlider.setBounds(
        transportBar.removeFromLeft(
            juce::jmin(150, transportBar.getWidth())));
    masterVolumeSlider.setBounds(transportBar.removeFromRight(140));

    area.removeFromTop(6);

    // Toolbar row.
    auto toolbar = area.removeFromTop(30);

    std::array<juce::TextButton*, 9> toolbarButtons = {
        &addAudioButton, &addMidiButton, &addInstrumentButton,
        &pluginButton, &ioSetupButton, &settingsButton,
        &renderButton, &saveButton, &openButton
    };

    const int buttonWidth = toolbar.getWidth()
                            / (int) toolbarButtons.size();

    for (auto* button : toolbarButtons)
    {
        auto bounds = toolbar.removeFromLeft(buttonWidth);
        button->setBounds(bounds.reduced(2, 0));
    }

    area.removeFromTop(6);

    // Status line at the very bottom.
    statusLabel.setBounds(area.removeFromBottom(20));
    area.removeFromBottom(4);

    // Mixer band at the bottom: input meter + strips. Tall
    // enough for the full Pro Tools strip stack (inserts, sends,
    // pan, M/S, fader, name plate).
    auto mixerBand = area.removeFromBottom(258);
    mixerLabel.setBounds(mixerBand.removeFromTop(18));
    mixerBand.removeFromTop(4);

    inputMeter.setBounds(mixerBand.removeFromLeft(190));
    mixerBand.removeFromLeft(8);

    const int stripWidth = numberOfStrips > 0
        ? mixerBand.getWidth() / numberOfStrips
        : 0;

    for (int i = 0; i < numberOfStrips; ++i)
    {
        auto stripArea = mixerBand.removeFromLeft(stripWidth);
        strips[i]->setBounds(stripArea.reduced(2, 0));
    }

    area.removeFromBottom(6);

    // Middle band: arrangement (left) + piano roll (right).
    const int arrangementWidth =
        static_cast<int>(area.getWidth() * 0.58);

    auto arrangementArea = area.removeFromLeft(arrangementWidth);
    arrangementLabel.setBounds(arrangementArea.removeFromTop(18));
    getArrangementView().setBounds(arrangementArea);

    area.removeFromLeft(8);

    pianoRollLabel.setBounds(area.removeFromTop(18));
    pianoRoll.setBounds(area);
}

void FusionMainInterface::timerCallback()
{
    // Session housekeeping: recording watchdog, track-control
    // sync, autosave.
    session.periodicService();

    recordButton.setToggleState(
        session.isRecording(), juce::dontSendNotification);

    for (auto& strip : strips)
        if (strip != nullptr)
            strip->refreshInsertSlots();

    updateTransportReadout();
}

void FusionMainInterface::updateTransportReadout()
{
    auto& transport = getTransport();
    auto& arrangementView = getArrangementView();

    const double position = transport.getPositionInSeconds();
    const double tempo = transport.getTempo();

    // Bars|beats|ticks, the Pro Tools main counter: 960 ticks
    // per quarter note. The beat unit follows the time
    // signature, taken from the arrangement's ruler because
    // TransportController exposes no signature getter.
    const auto& ruler = arrangementView.getTimelineRuler();
    const int numerator = juce::jmax(
        1, ruler.getTimeSignatureNumerator());
    const int denominator = juce::jmax(
        1, ruler.getTimeSignatureDenominator());

    const double quarterBeats = position * tempo / 60.0;
    const double beatUnits =
        quarterBeats * static_cast<double>(denominator) / 4.0;

    const int bar = static_cast<int>(
                        std::floor(
                            beatUnits
                            / static_cast<double>(numerator)))
                    + 1;
    const int beat = static_cast<int>(std::floor(beatUnits))
                         % numerator
                     + 1;
    const double beatFraction =
        beatUnits - std::floor(beatUnits);
    const int ticks = static_cast<int>(
        beatFraction * 960.0 * 4.0
        / static_cast<double>(denominator));

    positionLabel.setText(
        juce::String(bar) + "| " + juce::String(beat) + "| "
            + juce::String(ticks).paddedLeft('0', 3),
        juce::dontSendNotification
    );

    arrangementView.setPlayheadPosition(position);

    pianoRoll.setPlayheadBeat(
        position * transport.getTempo() / 60.0
    );
}

void FusionMainInterface::reloadMidiFromPianoRoll()
{
    // The roll's current notes replace the integration's clip:
    // clear, then load (loadNotes adds a clip and returns false
    // for an empty roll, which is exactly the cleared state).
    auto& integration = session.getMidiIntegration();

    integration.clearSequences();
    integration.loadNotes(pianoRoll);
}

//==============================================================================
// Recovery prompt (the session never applies a recovery silently)
//==============================================================================

void FusionMainInterface::promptForRecovery()
{
    juce::AlertWindow::showAsync(
        juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::QuestionIcon)
            .withTitle("Recover session")
            .withMessage(
                "FusionOdysseyPro found an autosaved session from a "
                "previous run that did not close cleanly.\n\n"
                "Recover it?")
            .withButton("Recover", 1)
            .withButton("Discard", 0),
        [this](int result)
        {
            if (result == 1)
                session.loadRecovery();
            else
                session.discardRecovery();
        }
    );
}

//==============================================================================
// Command registry
//==============================================================================

bool FusionMainInterface::keyPressed(const juce::KeyPress& key)
{
    if (commandManager.getKeyMappings()->keyPressed(key, this))
        return true;

    return juce::Component::keyPressed(key);
}

juce::ApplicationCommandTarget*
FusionMainInterface::getNextCommandTarget()
{
    return nullptr;
}

void FusionMainInterface::getAllCommands(
    juce::Array<juce::CommandID>& commands)
{
    commands.add(CommandIDs::togglePlay);
    commands.add(CommandIDs::stopTransport);
    commands.add(CommandIDs::toggleRecord);
    commands.add(CommandIDs::saveProject);
    commands.add(CommandIDs::openProject);
    commands.add(CommandIDs::goToStart);
}

void FusionMainInterface::getCommandInfo(
    juce::CommandID commandID,
    juce::ApplicationCommandInfo& result)
{
    switch (commandID)
    {
        case CommandIDs::togglePlay:
            result.setInfo("Play / Stop", "Toggle playback",
                           "Transport", 0);
            break;

        case CommandIDs::stopTransport:
            result.setInfo("Stop", "Stop the transport",
                           "Transport", 0);
            break;

        case CommandIDs::toggleRecord:
            result.setInfo("Record", "Toggle recording",
                           "Transport", 0);
            break;

        case CommandIDs::saveProject:
            result.setInfo("Save Project", "Save the project",
                           "Project", 0);
            break;

        case CommandIDs::openProject:
            result.setInfo("Open Project", "Open a project",
                           "Project", 0);
            break;

        case CommandIDs::goToStart:
            result.setInfo("Go to Start",
                           "Return the playhead to the start",
                           "Transport", 0);
            break;

        default:
            break;
    }
}

bool FusionMainInterface::perform(const InvocationInfo& info)
{
    switch (info.commandID)
    {
        case CommandIDs::togglePlay:
            if (session.isPlaying())
                session.stopPlayback();
            else
                session.startPlayback();
            return true;

        case CommandIDs::stopTransport:
            session.stopPlayback();
            return true;

        case CommandIDs::toggleRecord:
            if (session.isRecording())
                session.stopRecording();
            else
                session.startRecording();
            return true;

        case CommandIDs::saveProject:
            chooseSaveProject();
            return true;

        case CommandIDs::openProject:
            chooseOpenProject();
            return true;

        case CommandIDs::goToStart:
            session.goToStart();
            return true;

        default:
            return false;
    }
}

//==============================================================================
// Dialogs and choosers (moved from MainComponent)
//==============================================================================

void FusionMainInterface::showPluginBrowser()
{
    auto& pluginHost = session.getPluginHost();

    juce::StringArray plugins = pluginHost.getAvailablePlugins();

    juce::String message;

    if (plugins.isEmpty())
    {
        message =
            "No plugins have been discovered yet.\n\n"
            "Plugin scanning can take time. Use the scan option to search "
            "your installed plugin locations.";
    }
    else
    {
        message = "Available plugins:\n\n";

        for (const auto& plugin : plugins)
            message += plugin + "\n";
    }

    juce::AlertWindow::showMessageBoxAsync(
        juce::MessageBoxIconType::InfoIcon,
        "FusionOdysseyPro Plugin Browser",
        message
    );
}

void FusionMainInterface::scanPlugins()
{
    statusLabel.setText(
        "Scanning installed plugins. This may take some time...",
        juce::dontSendNotification
    );

    // Initial implementation: synchronous scan.
    // A background scanning system should replace this
    // before this feature is used in a production DAW.

    session.getPluginHost().scanForPlugins();

    statusLabel.setText(
        "Plugin scan completed.",
        juce::dontSendNotification
    );

    showPluginBrowser();
}

void FusionMainInterface::showAudioSettings()
{
    juce::DialogWindow::LaunchOptions options;

    options.content.setOwned(
        new juce::AudioDeviceSelectorComponent(
            session.getAudioEngine().getDeviceManager(),
            0,
            256,
            1,
            256,
            true,
            true,
            true,
            false
        )
    );

    options.dialogTitle = "FusionOdysseyPro Audio Settings";

    options.dialogBackgroundColour =
        juce::Colour(35, 38, 46);

    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;

    options.launchAsync();
}

void FusionMainInterface::showIOSetup()
{
    IOSetupDialog::showIOSetupDialog(session.getIOConfiguration());

    // The dialog edits the model in place (and writes it back
    // to the setup file on every edit); the session pushes the
    // result into the engine.
    session.applyIOConfiguration();
}

void FusionMainInterface::chooseSaveProject()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Save FusionOdysseyPro Project",
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory
        ),
        "*.fusionproj"
    );

    chooser->launchAsync(
        juce::FileBrowserComponent::saveMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fileChooser)
        {
            juce::File destination = fileChooser.getResult();

            if (destination == juce::File())
                return;

            if (!destination.hasFileExtension("fusionproj"))
                destination =
                    destination.withFileExtension("fusionproj");

            session.saveProjectTo(destination);
        }
    );
}

void FusionMainInterface::chooseOpenProject()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Open FusionOdysseyPro Project",
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory
        ),
        "*.fusionproj"
    );

    chooser->launchAsync(
        juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fileChooser)
        {
            juce::File source = fileChooser.getResult();

            if (source == juce::File())
                return;

            session.openProjectFrom(source);
        }
    );
}

void FusionMainInterface::chooseRender()
{
    if (session.getNumArrangementRegions() == 0)
    {
        statusLabel.setText(
            "There are no arrangement regions to render.",
            juce::dontSendNotification
        );

        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Export FusionOdysseyPro Project",
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory
        ),
        "*.wav"
    );

    chooser->launchAsync(
        juce::FileBrowserComponent::saveMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fileChooser)
        {
            juce::File destination = fileChooser.getResult();

            if (destination == juce::File())
                return;

            if (!destination.hasFileExtension("wav"))
                destination = destination.withFileExtension("wav");

            session.renderProjectTo(destination);
        }
    );
}

//==============================================================================
// Access
//==============================================================================

FusionSession& FusionMainInterface::getSession()
{
    return session;
}

TimelineClipArrangement&
FusionMainInterface::getArrangementView()
{
    return session.getTimelineArrangement();
}

PianoRollEditor& FusionMainInterface::getPianoRoll()
{
    return pianoRoll;
}

TransportController& FusionMainInterface::getTransport()
{
    return session.getTransportController();
}

MixerEngine& FusionMainInterface::getMixerEngine()
{
    return session.getProfessionalMixer().getMixerEngine();
}

AudioEngine& FusionMainInterface::getAudioEngine()
{
    return session.getAudioEngine();
}
