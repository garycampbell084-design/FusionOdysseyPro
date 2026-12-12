#include "MainComponent.h"

//==============================================================
// Constructor
//==============================================================

MainComponent::MainComponent()
    : inputMeter(audioEngine)
{
    initializeInterface();
    initializeAudio();
    initializePluginSystem();

    startTimerHz(5);
}

//==============================================================
// Destructor
//==============================================================

MainComponent::~MainComponent()
{
    stopTimer();

    if (recordingEngine.isRecording())
        recordingEngine.stopRecording();

    audioEngine.shutdown();
}

//==============================================================
// Initialize the interface
//==============================================================

void MainComponent::initializeInterface()
{
    setSize(1400, 850);

    titleLabel.setText("FUSION DAW", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(28.0f, juce::Font::bold));
    titleLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white
    );

    statusLabel.setText(
        "Initializing Fusion DAW...",
        juce::dontSendNotification
    );

    statusLabel.setFont(juce::Font(13.0f));
    statusLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::lightgrey
    );

    tempoLabel.setText(
        "TEMPO: 120 BPM",
        juce::dontSendNotification
    );

    tempoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white
    );

    addAndMakeVisible(titleLabel);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(tempoLabel);

    // Transport controls

    addAndMakeVisible(playButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(recordButton);

    playButton.onClick = [this]()
    {
        startPlayback();
    };

    stopButton.onClick = [this]()
    {
        stopPlayback();
    };

    recordButton.onClick = [this]()
    {
        startRecording();
    };

    // Track controls

    addAndMakeVisible(addAudioTrackButton);
    addAndMakeVisible(addMidiTrackButton);
    addAndMakeVisible(addInstrumentTrackButton);

    addAudioTrackButton.onClick = [this]()
    {
        addAudioTrack();
    };

    addMidiTrackButton.onClick = [this]()
    {
        addMidiTrack();
    };

    addInstrumentTrackButton.onClick = [this]()
    {
        addInstrumentTrack();
    };

    // System controls

    addAndMakeVisible(mixerButton);
    addAndMakeVisible(pluginButton);
    addAndMakeVisible(settingsButton);
    addAndMakeVisible(renderButton);

    mixerButton.onClick = [this]()
    {
        showMixer();
    };

    pluginButton.onClick = [this]()
    {
        showPluginBrowser();
    };

    settingsButton.onClick = [this]()
    {
        showAudioSettings();
    };

    renderButton.onClick = [this]()
    {
        renderProject();
    };

    // Master volume

    masterVolumeSlider.setRange(0.0, 2.0, 0.01);
    masterVolumeSlider.setValue(1.0);
    masterVolumeSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        75,
        20
    );

    masterVolumeSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colours::white
    );

    masterVolumeSlider.setTextValueSuffix(" Master");

    masterVolumeSlider.onValueChange = [this]()
    {
        updateMasterVolume();
    };

    addAndMakeVisible(masterVolumeSlider);

    // Tempo control

    tempoSlider.setRange(40.0, 300.0, 1.0);
    tempoSlider.setValue(120.0);
    tempoSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        75,
        20
    );

    tempoSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colours::white
    );

    tempoSlider.onValueChange = [this]()
    {
        const double bpm = tempoSlider.getValue();

        midiEngine.setTempo(bpm);
        arrangement.setTempo(bpm);

        tempoLabel.setText(
            "TEMPO: " + juce::String(bpm, 0) + " BPM",
            juce::dontSendNotification
        );
    };

    addAndMakeVisible(tempoSlider);

    // Input meter

    addAndMakeVisible(inputMeter);
}

//==============================================================
// Initialize audio engine
//==============================================================

void MainComponent::initializeAudio()
{
    audioInitialized = audioEngine.initialize();

    if (audioInitialized)
    {
        audioEngine.setRecordingEngine(&recordingEngine);
        audioEngine.setMixer(&mixer);

        mixer.prepareToPlay(
            audioEngine.getSampleRate(),
            audioEngine.getBufferSize(),
            2
        );

        auto* device =
            audioEngine.getDeviceManager().getCurrentAudioDevice();

        if (device != nullptr)
        {
            int inputChannels =
                device->getActiveInputChannels().countNumberOfSetBits();

            inputMeter.setChannelCount(
                juce::jmax(1, inputChannels)
            );
        }

        statusLabel.setText(
            "Audio device initialized.",
            juce::dontSendNotification
        );
    }
    else
    {
        statusLabel.setText(
            "Audio device initialization failed. Check Audio Settings.",
            juce::dontSendNotification
        );
    }
}

//==============================================================
// Initialize plugin system
//==============================================================

void MainComponent::initializePluginSystem()
{
    pluginHost.initialize();
}

//==============================================================
// Paint interface
//==============================================================

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(24, 26, 32));

    // Header

    g.setColour(juce::Colour(35, 38, 46));
    g.fillRect(0, 0, getWidth(), 75);

    // Left sidebar

    g.setColour(juce::Colour(30, 33, 40));
    g.fillRect(0, 75, 220, getHeight() - 75);

    // Arrangement background

    g.setColour(juce::Colour(19, 21, 26));
    g.fillRect(220, 75, getWidth() - 220, getHeight() - 75);

    // Arrangement title

    g.setColour(juce::Colours::white);
    g.setFont(16.0f);

    g.drawText(
        "ARRANGEMENT",
        240,
        155,
        300,
        25,
        juce::Justification::left
    );

    // Track rows

    const int firstTrackY = 200;
    const int trackHeight = 75;

    for (int i = 0; i < trackManager.getNumTracks(); ++i)
    {
        const DAWTrack* track = trackManager.getTrackAt(i);

        if (track == nullptr)
            continue;

        const int y = firstTrackY + (i * trackHeight);

        g.setColour(juce::Colour(38, 41, 49));

        g.fillRoundedRectangle(
            235.0f,
            static_cast<float>(y),
            static_cast<float>(getWidth() - 260),
            65.0f,
            5.0f
        );

        g.setColour(track->colour);

        g.fillRoundedRectangle(
            235.0f,
            static_cast<float>(y),
            7.0f,
            65.0f,
            3.0f
        );

        g.setColour(juce::Colours::white);
        g.setFont(15.0f);

        g.drawText(
            track->name,
            255,
            y + 8,
            180,
            22,
            juce::Justification::left
        );

        juce::String typeName = "AUDIO";

        if (track->type == TrackType::MIDI)
            typeName = "MIDI";
        else if (track->type == TrackType::Instrument)
            typeName = "INSTRUMENT";

        g.setColour(juce::Colours::lightgrey);
        g.setFont(11.0f);

        g.drawText(
            typeName,
            255,
            y + 33,
            150,
            18,
            juce::Justification::left
        );

        // Empty arrangement lane

        g.setColour(juce::Colour(48, 52, 62));

        g.fillRoundedRectangle(
            450.0f,
            static_cast<float>(y + 8),
            static_cast<float>(getWidth() - 490),
            48.0f,
            4.0f
        );

        if (track->muted)
        {
            g.setColour(juce::Colours::orange);
            g.drawText(
                "MUTED",
                getWidth() - 100,
                y + 20,
                60,
                20,
                juce::Justification::centred
            );
        }
    }

    if (trackManager.getNumTracks() == 0)
    {
        g.setColour(juce::Colours::grey);
        g.setFont(16.0f);

        g.drawText(
            "Add an audio, MIDI, or instrument track to begin.",
            250,
            230,
            650,
            35,
            juce::Justification::left
        );
    }

    // Bottom status area

    g.setColour(juce::Colour(35, 38, 46));

    g.fillRect(
        0,
        getHeight() - 35,
        getWidth(),
        35
    );
}

//==============================================================
// Resize interface
//==============================================================

void MainComponent::resized()
{
    const int width = getWidth();

    titleLabel.setBounds(20, 10, 250, 50);

    playButton.setBounds(260, 17, 75, 35);
    stopButton.setBounds(345, 17, 75, 35);
    recordButton.setBounds(430, 17, 90, 35);

    tempoLabel.setBounds(540, 18, 150, 25);
    tempoSlider.setBounds(680, 5, 110, 60);

    masterVolumeSlider.setBounds(width - 190, 5, 180, 60);

    addAudioTrackButton.setBounds(15, 100, 190, 35);
    addMidiTrackButton.setBounds(15, 145, 190, 35);
    addInstrumentTrackButton.setBounds(15, 190, 190, 35);

    mixerButton.setBounds(15, 270, 190, 35);
    pluginButton.setBounds(15, 315, 190, 35);
    settingsButton.setBounds(15, 360, 190, 35);
    renderButton.setBounds(15, 405, 190, 35);

    statusLabel.setBounds(
        15,
        getHeight() - 32,
        getWidth() - 30,
        25
    );

    inputMeter.setBounds(
        235,
        85,
        getWidth() - 255,
        75
    );
}

//==============================================================
// Timer
//==============================================================

void MainComponent::timerCallback()
{
    updateStatus();
    repaint();
}

//==============================================================
// Playback controls
//==============================================================

void MainComponent::startPlayback()
{
    if (!audioInitialized)
    {
        statusLabel.setText(
            "Cannot start: audio device is not initialized.",
            juce::dontSendNotification
        );

        return;
    }

    audioEngine.startPlayback();

    transportPlaying = true;

    statusLabel.setText(
        "Transport enabled. Audio playback pipeline is not connected yet.",
        juce::dontSendNotification
    );
}

void MainComponent::stopPlayback()
{
    const bool wasRecording = recordingEngine.isRecording();

    if (wasRecording)
        stopRecording();

    audioEngine.stopPlayback();

    transportPlaying = false;

    if (!wasRecording)
    {
        statusLabel.setText(
            "Transport stopped.",
            juce::dontSendNotification
        );
    }
}

//==============================================================
// Recording controls
//==============================================================

void MainComponent::startRecording()
{
    if (!audioInitialized)
    {
        statusLabel.setText(
            "Cannot record: audio device is not initialized.",
            juce::dontSendNotification
        );
        return;
    }

    if (recordingEngine.isRecording())
    {
        statusLabel.setText(
            "Recording is already active.",
            juce::dontSendNotification
        );
        return;
    }

    auto* device =
        audioEngine.getDeviceManager().getCurrentAudioDevice();

    if (device == nullptr)
    {
        statusLabel.setText(
            "No audio device is currently available.",
            juce::dontSendNotification
        );
        return;
    }

    const int inputChannels =
        device->getActiveInputChannels().countNumberOfSetBits();

    if (inputChannels < 1)
    {
        statusLabel.setText(
            "No active audio inputs. Check your audio settings.",
            juce::dontSendNotification
        );
        return;
    }

    juce::File recordingFolder =
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory
        ).getChildFile("FusionDAW")
         .getChildFile("Recordings");

    if (!recordingFolder.createDirectory())
    {
        statusLabel.setText(
            "Could not create the recording folder.",
            juce::dontSendNotification
        );
        return;
    }

    const juce::String timestamp =
        juce::Time::getCurrentTime().formatted(
            "%Y-%m-%d_%H-%M-%S"
        );

    juce::File destination =
        recordingFolder.getChildFile(
            "Fusion_Take_" + timestamp + ".wav"
        );

    // Avoid overwriting a previous take.
    int suffix = 1;

    while (destination.existsAsFile())
    {
        destination = recordingFolder.getChildFile(
            "Fusion_Take_" + timestamp +
            "_" + juce::String(suffix++) + ".wav"
        );
    }

    const bool success = recordingEngine.startRecording(
        destination,
        audioEngine.getSampleRate(),
        inputChannels
    );

    if (!success)
    {
        statusLabel.setText(
            "Recording failed: " + recordingEngine.getLastError(),
            juce::dontSendNotification
        );
        return;
    }

    audioEngine.startRecording();

    statusLabel.setText(
        "RECORDING: " + destination.getFileName(),
        juce::dontSendNotification
    );
}

void MainComponent::stopRecording()
{
    audioEngine.stopRecording();

    recordingEngine.stopRecording();

    const juce::File completedFile =
        recordingEngine.getRecordingFile();

    if (completedFile.existsAsFile())
    {
        statusLabel.setText(
            "Recording saved: " + completedFile.getFullPathName(),
            juce::dontSendNotification
        );
    }
    else
    {
        statusLabel.setText(
            "Recording stopped. No recording file was created.",
            juce::dontSendNotification
        );
    }
}

//==============================================================
// Track creation
//==============================================================

void MainComponent::addAudioTrack()
{
    const int number = trackManager.getNumTracks() + 1;

    juce::String name = "Audio " + juce::String(number);

    trackManager.addTrack(
        TrackType::Audio,
        name
    );

    mixer.addChannel(name);

    statusLabel.setText(
        "Created " + name,
        juce::dontSendNotification
    );

    repaint();
}

void MainComponent::addMidiTrack()
{
    const int number = trackManager.getNumTracks() + 1;

    juce::String name = "MIDI " + juce::String(number);

    trackManager.addTrack(
        TrackType::MIDI,
        name
    );

    mixer.addChannel(name);

    statusLabel.setText(
        "Created " + name,
        juce::dontSendNotification
    );

    repaint();
}

void MainComponent::addInstrumentTrack()
{
    const int number = trackManager.getNumTracks() + 1;

    juce::String name = "Instrument " + juce::String(number);

    trackManager.addTrack(
        TrackType::Instrument,
        name
    );

    mixer.addChannel(name);

    statusLabel.setText(
        "Created " + name,
        juce::dontSendNotification
    );

    repaint();
}

//==============================================================
// Mixer
//==============================================================

void MainComponent::showMixer()
{
    statusLabel.setText(
        "Mixer channel data is available. Full channel routing and mixer UI are still being developed.",
        juce::dontSendNotification
    );
}

void MainComponent::updateMasterVolume()
{
    mixer.setMasterVolume(
        static_cast<float>(masterVolumeSlider.getValue())
    );
}

//==============================================================
// Plugin browser
//==============================================================

void MainComponent::showPluginBrowser()
{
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
        "Fusion DAW Plugin Browser",
        message
    );
}

void MainComponent::scanPlugins()
{
    statusLabel.setText(
        "Scanning installed plugins. This may take some time...",
        juce::dontSendNotification
    );

    // Initial implementation: synchronous scan.
    // A background scanning system should replace this
    // before this feature is used in a production DAW.

    pluginHost.scanForPlugins();

    statusLabel.setText(
        "Plugin scan completed.",
        juce::dontSendNotification
    );

    showPluginBrowser();
}

//==============================================================
// Audio settings
//==============================================================

void MainComponent::showAudioSettings()
{
    juce::DialogWindow::LaunchOptions options;

    options.content.setOwned(
        new juce::AudioDeviceSelectorComponent(
            audioEngine.getDeviceManager(),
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

    options.dialogTitle = "Fusion DAW Audio Settings";

    options.dialogBackgroundColour =
        juce::Colour(35, 38, 46);

    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;

    options.launchAsync();
}

//==============================================================
// Render project
//==============================================================

void MainComponent::renderProject()
{
    if (arrangement.getNumRegions() == 0)
    {
        statusLabel.setText(
            "There are no arrangement regions to render.",
            juce::dontSendNotification
        );

        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Export Fusion DAW Project",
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

            statusLabel.setText(
                "Rendering project...",
                juce::dontSendNotification
            );

            // Initial implementation renders synchronously.
            // A background render job will be needed for large projects.

            const bool success = renderEngine.renderArrangement(
                arrangement,
                audioEngine.getSampleRate(),
                24,
                destination
            );

            if (success)
            {
                statusLabel.setText(
                    "Render completed: " + destination.getFileName(),
                    juce::dontSendNotification
                );
            }
            else
            {
                statusLabel.setText(
                    "Render failed: " + renderEngine.getLastError(),
                    juce::dontSendNotification
                );
            }
        }
    );
}

//==============================================================
// Status updates
//==============================================================

void MainComponent::updateStatus()
{
    if (!audioInitialized)
        return;

    if (transportPlaying)
    {
        statusLabel.setText(
            "Transport: PLAYING | Tracks: " +
            juce::String(trackManager.getNumTracks()) +
            " | Audio engine active",
            juce::dontSendNotification
        );
    }
}
