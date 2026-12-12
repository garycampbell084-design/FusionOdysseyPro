#pragma once

#include <JuceHeader.h>
#include <array>
#include <memory>

#include "FusionSession.h"
#include "InputMeter.h"
#include "FusionLookAndFeel.h"
#include "PianoRollEditor.h"

//==============================================================================
// FusionDAW - FusionMainInterface (Step 51, adopted in Completion
// Item 1)
//
// The professional workspace, and now the application's root
// window. It owns exactly one FusionSession - the
// session/controller object that holds the audio engine, the
// integrated callback path, the ProfessionalMixer, the recording
// -> timeline flow, the MIDI instrument integration, the
// automation driver and the ProjectManager - and presents it:
//
//   - transport bar (buttons + Pro Tools counter) whose buttons
//     invoke the command registry, not the session directly
//   - a toolbar row: track creation, plugin browser, I/O Setup,
//     audio settings, render, project save / open
//   - the session's own TimelineClipArrangement as the
//     arrangement view (the takes land here)
//   - PianoRollEditor; every edit reloads the roll's notes into
//     the session's MIDI instrument integration, so the roll is
//     the MIDI clip the instrument channel plays (this closes
//     Core Integration item 4's UI gap)
//   - InputMeter fed by the session's AudioEngine
//   - a mixer strip area whose strips drive the session's
//     ProfessionalMixer channels - the same channels the engine
//     hears: insert slots read the real insert chains, sends are
//     the routing layer's post-fader sends, and volume / pan /
//     mute / solo write the live MixerEngine state
//   - a status line fed by the session's status reports
//     (including the plugin load report after a project open)
//
// Command registry: an ApplicationCommandManager with the
// transport and project commands registered; the keyboard
// shortcuts Gary agreed are routed through it - Space =
// play/stop, Ctrl+S = save project, Ctrl+O = open project,
// Home = go to start.
//
// The session's arrangement starts empty: lanes are real (a
// recorded take creates its track's lane), not the decorative
// starter lanes this window used to draw on its own throwaway
// arrangement in Step 51.
//
// Layout is fully proportional inside resized() and the default
// size (1100 x 640) fits the 1280 x 720 target screen.
//==============================================================================

class FusionMainInterface : public juce::Component,
                            public juce::Timer,
                            public juce::ApplicationCommandTarget
{
public:
    // The command registry's command IDs.
    enum CommandIDs
    {
        togglePlay    = 0x1001,
        stopTransport = 0x1002,
        toggleRecord  = 0x1003,
        saveProject   = 0x1004,
        openProject   = 0x1005,
        goToStart     = 0x1006
    };

    FusionMainInterface();
    ~FusionMainInterface() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void timerCallback() override;

    bool keyPressed(const juce::KeyPress& key) override;

    //==========================================================================
    // ApplicationCommandTarget

    juce::ApplicationCommandTarget* getNextCommandTarget() override;
    void getAllCommands(
        juce::Array<juce::CommandID>& commands) override;
    void getCommandInfo(
        juce::CommandID commandID,
        juce::ApplicationCommandInfo& result) override;
    bool perform(const InvocationInfo& info) override;

    //==========================================================================
    // Access

    FusionSession& getSession();
    TimelineClipArrangement& getArrangementView();
    PianoRollEditor& getPianoRoll();
    TransportController& getTransport();
    MixerEngine& getMixerEngine();
    AudioEngine& getAudioEngine();

    static constexpr int numberOfStrips = 8;

private:
    // One mixer strip in the Pro Tools Mix-window layout, top to
    // bottom: INSERTS label + two insert slots, SENDS label + two
    // send level sliders, pan knob, M / S toggles, volume fader,
    // and the track name on a coloured plate at the bottom.
    // Everything on the strip drives the session's
    // ProfessionalMixer channel of the same index - the channel
    // the audio engine actually renders.
    class MixerStrip : public juce::Component
    {
    public:
        MixerStrip(ProfessionalMixer& mixer, int channelIndex);

        void paint(juce::Graphics& g) override;
        void resized() override;

        void setStripName(const juce::String& name);
        void setPlateColour(juce::Colour colour);

        // Re-reads the channel's insert chain into the two slot
        // labels (first two effects, or "Empty").
        void refreshInsertSlots();

    private:
        ProfessionalMixer& professionalMixer;
        int channel;

        juce::Colour plateColour { 0xff4a6a8a };

        juce::Label insertsLabel;
        juce::Label insertSlot1;
        juce::Label insertSlot2;
        juce::Label sendsLabel;
        juce::Slider sendSlider1;
        juce::Slider sendSlider2;
        juce::Label ioLabel;
        juce::Slider panSlider;
        juce::ToggleButton muteButton;
        juce::ToggleButton soloButton;
        juce::Slider volumeSlider;
        juce::Label nameLabel;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerStrip)
    };

    // Member order matters: the session is constructed first and
    // destroyed last - the input meter holds a reference to its
    // engine and the strips hold its mixer.
    FusionSession session;
    InputMeter inputMeter;
    FusionLookAndFeel fusionLookAndFeel;

    juce::ApplicationCommandManager commandManager;

    PianoRollEditor pianoRoll;

    juce::TextButton playButton { "PLAY" };
    juce::TextButton stopButton { "STOP" };
    juce::TextButton recordButton { "REC" };

    juce::Label positionLabel;
    juce::Label tempoLabel;
    juce::Slider tempoSlider;
    juce::Slider masterVolumeSlider;

    juce::TextButton addAudioButton { "ADD AUDIO" };
    juce::TextButton addMidiButton { "ADD MIDI" };
    juce::TextButton addInstrumentButton { "ADD INST" };
    juce::TextButton pluginButton { "PLUGINS" };
    juce::TextButton ioSetupButton { "I/O SETUP" };
    juce::TextButton settingsButton { "SETTINGS" };
    juce::TextButton renderButton { "RENDER" };
    juce::TextButton saveButton { "SAVE" };
    juce::TextButton openButton { "OPEN" };

    juce::Label arrangementLabel;
    juce::Label pianoRollLabel;
    juce::Label mixerLabel;
    juce::Label statusLabel;

    std::array<std::unique_ptr<MixerStrip>, numberOfStrips> strips;

    void updateTransportReadout();
    void reloadMidiFromPianoRoll();
    void promptForRecovery();

    void showPluginBrowser();
    void scanPlugins();
    void showAudioSettings();
    void showIOSetup();
    void chooseSaveProject();
    void chooseOpenProject();
    void chooseRender();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        FusionMainInterface
    )
};
