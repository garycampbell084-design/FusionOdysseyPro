#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>

#include "AudioEngine.h"
#include "RecordingEngine.h"
#include "TrackManager.h"
#include "Arrangement.h"
#include "MidiEngine.h"
#include "PluginHost.h"
#include "ExportEngine.h"
#include "RenderEngine.h"
#include "TransportController.h"
#include "AudioPlaybackEngine.h"
#include "IOConfiguration.h"

// Core Integration modules.
#include "ProfessionalMixer.h"
#include "MIDIInstrumentIntegration.h"
#include "MultitrackRecorder.h"
#include "RecordingArrangementIntegration.h"
#include "AutomationDriver.h"
#include "PluginSessionRestorer.h"
#include "ProjectManager.h"
#include "FusionSynth.h"
#include "AdvancedProduction.h" // AdvancedRecordingManager, CompingEngine
#include "TimelineClipArrangement.h"

//==============================================================================
// FusionDAW - FusionSession (Completion Item 1: adoption gate)
//
// The session/controller object. It owns the whole integrated
// session exactly as MainComponent used to - the audio engine and
// its integrated callback path, the ProfessionalMixer binding,
// the recording -> timeline placement, the MIDI instrument
// integration, the automation driver, the ProjectManager
// (save / open / autosave / recovery), the I/O Setup model and
// the render engine - but with no UI of its own.
//
// FusionMainInterface (now the application's root window) owns
// exactly one FusionSession and presents it. There is no second
// owner: MainComponent was retired when this extraction landed,
// so the app has precisely one live session path.
//
// User-visible messages are reported through onStatus; file
// choosers and dialogs stay with the hosting window, which calls
// the synchronous cores here (saveProjectTo / openProjectFrom /
// renderProjectTo).
//==============================================================================

class FusionSession
{
public:
    FusionSession();
    ~FusionSession();

    //==========================================================================
    // Lifecycle

    // Loads the saved I/O Setup, binds the integrated path into
    // the audio engine, starts the device, initialises the
    // plugin host and creates the project system. Returns true
    // when the audio device started.
    bool initialize();

    // Clean-exit shutdown: the recovery file is deleted (it only
    // survives when the app did not get to run this), the engine
    // is shut down and any live recording is stopped.
    void shutdown();

    bool isAudioInitialized() const;

    // Status sink the hosting window provides (its status line).
    std::function<void(const juce::String&)> onStatus;

    //==========================================================================
    // Transport

    void startPlayback();
    void stopPlayback();
    bool isPlaying() const;

    void startRecording();
    void stopRecording();
    bool isRecording() const;

    void goToStart();

    // Called from the hosting window's timer: the recording
    // watchdog, track-control -> mixer channel sync, and the
    // once-a-minute autosave to the recovery file.
    void periodicService();

    //==========================================================================
    // Tracks

    void addAudioTrack();
    void addMidiTrack();
    void addInstrumentTrack();

    //==========================================================================
    // Session-wide controls

    void setMasterVolume(double value);
    void setTempo(double bpm);
    double getTempo() const;

    //==========================================================================
    // Project (synchronous cores; the window owns the choosers)

    bool saveProjectTo(const juce::File& destination);
    bool openProjectFrom(const juce::File& source);
    juce::String getLastProjectError() const;

    bool hasPendingRecovery() const;
    bool loadRecovery();
    void discardRecovery();

    //==========================================================================
    // Render (RenderEngine, as the live window has always done)

    int getNumArrangementRegions() const;
    bool renderProjectTo(const juce::File& destination);
    juce::String getLastRenderError() const;

    //==========================================================================
    // I/O Setup

    IOConfiguration& getIOConfiguration();

    // Pushes the (possibly just edited) I/O Setup into the
    // engine so the callback's resolved mappings follow it.
    void applyIOConfiguration();

    //==========================================================================
    // Access for the hosting window

    AudioEngine& getAudioEngine();
    TransportController& getTransportController();
    TimelineClipArrangement& getTimelineArrangement();
    ProfessionalMixer& getProfessionalMixer();
    TrackManager& getTrackManager();
    PluginHost& getPluginHost();
    MIDIInstrumentIntegration& getMidiIntegration();
    RecordingArrangementIntegration& getRecordingIntegration();
    ProjectManager* getProjectManager();

    int getDeviceInputChannelCount();

    static constexpr int midiMixerChannel = 15;

private:
    void initializeAudio();
    void initializeProjectSystem();

    void placeFinishedTakeOnTimeline(const juce::File& takeFile);
    bool placeTakeOnTimeline(const juce::File& takeFile,
                             const juce::String& trackId);
    void syncTrackControlsToMixer();

    // Completion Item 3: surfaces the last project load's
    // plugin-restore report (misses included) on the status
    // line, when the load produced one.
    void reportPluginLoadReport();

    void reportStatus(const juce::String& message);

    //==========================================================================
    // Modules. Member order matters: the engine is constructed
    // first; the bridge and the recording integration are built
    // from the members above them in their constructor init lists.
    AudioEngine audioEngine;
    RecordingEngine recordingEngine;
    TrackManager trackManager;
    Arrangement arrangement;
    MidiEngine midiEngine;
    PluginHost pluginHost;
    ExportEngine exportEngine;
    RenderEngine renderEngine;
    TransportController transportController;
    AudioPlaybackEngine playbackEngine;

    ProfessionalMixer professionalMixer;
    MultitrackRecorder multitrackRecorder;
    MIDIInstrumentIntegration midiIntegration;
    FusionSynth builtinSynth;
    TimelineClipArrangement timelineArrangement;
    ArrangementPlaybackBridge playbackBridge;
    AdvancedRecordingManager recordingManager;
    CompingEngine compingEngine;
    RecordingArrangementIntegration recordingIntegration;
    AutomationEngine automationEngine;
    AutomationDriver automationDriver;
    PluginSessionRestorer pluginRestorer;
    std::unique_ptr<ProjectManager> projectManager;

    IOConfiguration ioConfiguration;

    bool audioInitialized = false;

    // Where the current take started on the transport clock and
    // which track it belongs to, plus the autosave deadline
    // (periodicService autosaves when it passes; the cadence is
    // wall-clock based so the window's timer rate does not
    // matter - MainComponent's was 5 Hz x 300 ticks = 60 s).
    double recordStartSeconds = 0.0;
    juce::String recordTrackId;
    juce::Time nextAutosaveTime;

    // True while a multitrack pass (Completion Item 2) is the
    // live recording: armed tracks are being captured by the
    // MultitrackRecorder instead of the single-take recorder.
    bool multitrackActive = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FusionSession)
};
