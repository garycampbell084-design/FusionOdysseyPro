#include "FusionSession.h"

//==============================================================================
// FusionSession - the session/controller object extracted from
// MainComponent for the FusionMainInterface adoption (Completion
// Item 1). The method bodies are MainComponent's proven logic
// with the UI stripped out: widgets became onStatus reports and
// synchronous cores the hosting window drives.
//==============================================================================

FusionSession::FusionSession()
    : playbackBridge(playbackEngine, timelineArrangement),
      recordingIntegration(
          recordingEngine,
          recordingManager,
          compingEngine,
          timelineArrangement,
          playbackBridge),
      pluginRestorer(pluginHost, professionalMixer)
{
}

FusionSession::~FusionSession()
{
    shutdown();
}

//==============================================================================
// Lifecycle
//==============================================================================

bool FusionSession::initialize()
{
    // Load the saved I/O Setup if one exists; the model already
    // holds the factory defaults when there is no file yet.
    const auto ioSetupFile = IOConfiguration::getDefaultIOSetupFile();

    if (ioSetupFile.existsAsFile())
        ioConfiguration.loadFromFile(ioSetupFile);

    initializeAudio();

    pluginHost.initialize();

    initializeProjectSystem();

    nextAutosaveTime =
        juce::Time::getCurrentTime() + juce::RelativeTime::seconds(60);

    return audioInitialized;
}

void FusionSession::shutdown()
{
    // Clean exit: the recovery file has done its job. It only
    // survives (and triggers the restore prompt next launch)
    // when the app did not get to run this.
    if (projectManager != nullptr)
        projectManager->deleteRecovery();

    if (multitrackRecorder.isRecording())
        multitrackRecorder.stopRecording();

    if (recordingEngine.isRecording())
        recordingEngine.stopRecording();

    audioEngine.shutdown();
}

bool FusionSession::isAudioInitialized() const
{
    return audioInitialized;
}

void FusionSession::initializeAudio()
{
    audioEngine.setRecordingEngine(&recordingEngine);

    // Core Integration: bind the integrated path BEFORE the
    // device starts, so audioDeviceAboutToStart prepares it with
    // the device's real settings. ProfessionalMixer is the live
    // channel path; the transport is the position authority; the
    // MIDI integration renders into its own mixer channel; the
    // automation driver evaluates lanes against the mixer.
    audioEngine.setProfessionalMixer(&professionalMixer);
    audioEngine.setMultitrackRecorder(&multitrackRecorder);
    audioEngine.setMidiIntegration(&midiIntegration);
    audioEngine.setMidiChannelIndex(midiMixerChannel);
    audioEngine.setTransportController(&transportController);
    audioEngine.setAutomationDriver(&automationDriver);

    automationDriver.setMixer(&professionalMixer);
    midiIntegration.setBuiltinSynth(&builtinSynth);

    // Audio Engine pass: hand the engine the I/O Setup loaded in
    // initialize() so the callback resolves and consumes the
    // named input/output paths. applyIOConfiguration() re-applies
    // it after every I/O Setup dialog edit session.
    audioEngine.setIOConfiguration(ioConfiguration);

    audioInitialized = audioEngine.initialize();

    if (audioInitialized)
    {
        playbackEngine.initialize(
            audioEngine.getSampleRate(),
            audioEngine.getBufferSize(),
            2
        );

        audioEngine.setPlaybackEngine(&playbackEngine);

        reportStatus("Audio device initialized.");
    }
    else
    {
        reportStatus(
            "Audio device initialization failed. Check Audio Settings.");
    }
}

void FusionSession::initializeProjectSystem()
{
    auto projectFolder =
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory
        ).getChildFile("FusionDAW");

    projectFolder.createDirectory();

    // ProjectManager persists the live object graph: the track
    // manager, the timeline's clip manager, the ProfessionalMixer's
    // own MixerEngine, the arrangement and the plugin host's
    // plugin descriptions.
    projectManager = std::make_unique<ProjectManager>(
        trackManager,
        timelineArrangement.getClipManager(),
        professionalMixer.getMixerEngine(),
        arrangement,
        pluginHost
    );

    projectManager->setRecoveryFile(
        projectFolder.getChildFile("FusionRecovery.fusionproj")
    );

    // Completion Item 3: bind the plugin session restorer so
    // saves capture the mixer's channel insert chains and loads
    // rebuild them (misses reported, never fatal). The restorer
    // creates hosted plugins at the device's configuration.
    projectManager->setPluginRestorer(&pluginRestorer);
    pluginRestorer.setAudioConfiguration(
        audioEngine.getSampleRate(),
        audioEngine.getBufferSize());

    // A recovery file at this point means the last session did
    // not exit cleanly (shutdown() deletes it on a clean exit),
    // so it is newer than the last clean save by construction.
    // The hosting window offers the restore - see
    // hasPendingRecovery() - it is never applied silently.
}

void FusionSession::reportStatus(const juce::String& message)
{
    if (onStatus != nullptr)
        onStatus(message);
}

//==============================================================================
// Transport
//==============================================================================

void FusionSession::startPlayback()
{
    if (!audioInitialized)
    {
        reportStatus("Cannot start: audio device is not initialized.");
        return;
    }

    playbackEngine.startPlayback();
    audioEngine.startPlayback();

    reportStatus("Playback started.");
}

void FusionSession::stopPlayback()
{
    const bool wasRecording = isRecording();

    if (wasRecording)
        stopRecording();

    audioEngine.stopPlayback();
    playbackEngine.stopPlayback();

    if (!wasRecording)
        reportStatus("Transport stopped.");
}

bool FusionSession::isPlaying() const
{
    return audioEngine.isPlaying();
}

void FusionSession::goToStart()
{
    transportController.setPositionInSeconds(0.0);
}

//==============================================================================
// Recording. With at least one armed track the MultitrackRecorder
// (Completion Item 2) captures one synchronized WAV per track
// from each track's resolved input path; with none armed, the
// single-take path below runs exactly as it always has - all
// active inputs into one file, placed on the first track.
//==============================================================================

void FusionSession::startRecording()
{
    if (!audioInitialized)
    {
        reportStatus("Cannot record: audio device is not initialized.");
        return;
    }

    if (isRecording())
    {
        reportStatus("Recording is already active.");
        return;
    }

    auto* device =
        audioEngine.getDeviceManager().getCurrentAudioDevice();

    if (device == nullptr || ! device->isOpen())
    {
        reportStatus("No audio device is currently available.");
        return;
    }

    const int inputChannels =
        device->getActiveInputChannels().countNumberOfSetBits();

    if (inputChannels < 1)
    {
        reportStatus("No active audio inputs. Check your audio settings.");
        return;
    }

    juce::File recordingFolder =
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory
        ).getChildFile("FusionDAW")
         .getChildFile("Recordings");

    if (!recordingFolder.createDirectory())
    {
        reportStatus("Could not create the recording folder.");
        return;
    }

    const juce::String timestamp =
        juce::Time::getCurrentTime().formatted(
            "%Y-%m-%d_%H-%M-%S"
        );

    // Completion Item 2: armed tracks record multitrack - one
    // file per track, named for the track, each fed only its
    // resolved input path's channels.
    std::vector<MultitrackRecorder::TrackRequest> multitrackRequests;

    for (int i = 0; i < trackManager.getNumTracks(); ++i)
    {
        auto* track = trackManager.getTrackAt(i);

        if (track == nullptr || !track->armed)
            continue;

        MultitrackRecorder::TrackRequest request;
        request.trackId = track->id.toString();
        request.inputPathName = track->inputPathName;

        juce::String safeName = track->name
            .replaceCharacter(' ', '_')
            .replaceCharacter('/', '_')
            .replaceCharacter('\\', '_');

        if (safeName.isEmpty())
            safeName = "Track";

        juce::File destination = recordingFolder.getChildFile(
            "Fusion_Take_" + timestamp + "_" + safeName + ".wav");

        int suffix = 1;

        while (destination.existsAsFile())
        {
            destination = recordingFolder.getChildFile(
                "Fusion_Take_" + timestamp + "_" + safeName +
                "_" + juce::String(suffix++) + ".wav");
        }

        request.destination = destination;
        multitrackRequests.push_back(request);
    }

    if (!multitrackRequests.empty())
    {
        recordStartSeconds = transportController.getPositionInSeconds();

        if (!multitrackRecorder.startRecording(
                multitrackRequests,
                ioConfiguration,
                audioEngine.getSampleRate(),
                audioEngine.getBufferSize()))
        {
            reportStatus(
                "Multitrack recording failed: " +
                multitrackRecorder.getLastError());
            return;
        }

        multitrackActive = true;

        audioEngine.startRecording();

        reportStatus(
            "RECORDING (multitrack): " +
            juce::String((int) multitrackRequests.size()) +
            " tracks");
        return;
    }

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

    // Audio Engine pass: the recorder must be started with the
    // channel count the engine will actually feed it - the
    // resolved capture count when an I/O configuration is set
    // (the factory defaults resolve to the active input count,
    // so the default setup is unchanged).
    const int recordChannels = audioEngine.getRecordingChannelCount();

    const bool success = recordingEngine.startRecording(
        destination,
        audioEngine.getSampleRate(),
        recordChannels > 0 ? recordChannels : inputChannels
    );

    if (!success)
    {
        reportStatus(
            "Recording failed: " + recordingEngine.getLastError());
        return;
    }

    // Core Integration: remember where on the transport clock
    // this take starts and which track it belongs to (the first
    // armed track, else the first track), so stopRecording() can
    // place the finished take on that track's timeline lane.
    recordStartSeconds = transportController.getPositionInSeconds();
    recordTrackId = "Recordings";

    for (int i = 0; i < trackManager.getNumTracks(); ++i)
    {
        auto* track = trackManager.getTrackAt(i);

        if (track != nullptr && track->armed)
        {
            recordTrackId = track->id.toString();
            break;
        }
    }

    if (recordTrackId == "Recordings" &&
        trackManager.getNumTracks() > 0)
    {
        auto* first = trackManager.getTrackAt(0);

        if (first != nullptr)
            recordTrackId = first->id.toString();
    }

    audioEngine.startRecording();

    reportStatus("RECORDING: " + destination.getFileName());
}

void FusionSession::stopRecording()
{
    audioEngine.stopRecording();

    // Completion Item 2: a multitrack pass lands every track's
    // take on that track's own timeline lane.
    if (multitrackActive)
    {
        multitrackActive = false;

        multitrackRecorder.stopRecording();

        const bool writeError = multitrackRecorder.hasWriteError();

        int placed = 0;

        for (const auto& take : multitrackRecorder.getCompletedTakes())
        {
            if (!take.file.existsAsFile())
                continue;

            if (placeTakeOnTimeline(take.file, take.trackId))
                ++placed;
        }

        if (writeError)
        {
            reportStatus(
                "Multitrack recording finished with a write error. "
                "Check the recording folder.");
        }
        else
        {
            reportStatus(
                "Multitrack recording stopped: " +
                juce::String(placed) + " take(s) on the timeline.");
        }

        return;
    }

    recordingEngine.stopRecording();

    const juce::File completedFile =
        recordingEngine.getRecordingFile();

    const auto error = recordingEngine.getLastError();
    if (error.isNotEmpty())
    {
        reportStatus("Recording failed: " + error + " File: "
                     + completedFile.getFullPathName());
    }
    else if (completedFile.existsAsFile())
    {
        // Core Integration: the take lands on the timeline (and
        // into the playback bridge) instead of just on disk.
        placeFinishedTakeOnTimeline(completedFile);
    }
    else
    {
        reportStatus(
            "Recording stopped. No recording file was created.");
    }
}

bool FusionSession::isRecording() const
{
    return recordingEngine.isRecording() ||
           multitrackRecorder.isRecording();
}

void FusionSession::placeFinishedTakeOnTimeline(
    const juce::File& takeFile)
{
    placeTakeOnTimeline(takeFile, recordTrackId);
}

bool FusionSession::placeTakeOnTimeline(
    const juce::File& takeFile,
    const juce::String& trackId)
{
    // The take's duration comes from the finished file itself.
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(takeFile)
    );

    if (reader == nullptr || reader->sampleRate <= 0.0)
    {
        reportStatus(
            "Recording saved: " + takeFile.getFullPathName() +
                " (could not read it back for the timeline)");
        return false;
    }

    const double duration =
        (double) reader->lengthInSamples / reader->sampleRate;

    reader.reset();

    const juce::String takeId =
        recordingIntegration.recordTakeFinished(
            takeFile,
            trackId,
            recordStartSeconds,
            duration
        );

    if (takeId.isNotEmpty())
    {
        reportStatus(
            "Take placed on the timeline: " +
                takeFile.getFileName());
        return true;
    }

    reportStatus(
        "Recording saved: " + takeFile.getFullPathName() +
            " (timeline placement failed: " +
            recordingIntegration.getLastError() + ")");
    return false;
}

//==============================================================================
// Periodic service
//==============================================================================

void FusionSession::periodicService()
{
    auto* device = audioEngine.getDeviceManager().getCurrentAudioDevice();
    audioInitialized = device != nullptr && device->isOpen();

    // Recording watchdog (MainComponent's timer did this): a
    // write error, or the device stopping under a live take,
    // ends the recording cleanly instead of losing it silently.
    if (recordingEngine.isRecording()
        && (recordingEngine.hasWriteError() || ! audioEngine.isRecording()))
    {
        const bool interrupted = ! audioEngine.isRecording();
        stopRecording();
        if (interrupted && ! recordingEngine.hasWriteError())
            reportStatus("Recording interrupted: audio device stopped.");
    }

    if (multitrackRecorder.isRecording()
        && (multitrackRecorder.hasWriteError() ||
            ! audioEngine.isRecording()))
    {
        const bool interrupted = ! audioEngine.isRecording();
        stopRecording();
        if (interrupted && ! multitrackRecorder.hasWriteError())
            reportStatus("Recording interrupted: audio device stopped.");
    }

    // Track state drives the real mixer channels, and the
    // project autosaves to its recovery file once a minute.
    syncTrackControlsToMixer();

    if (projectManager != nullptr &&
        juce::Time::getCurrentTime() >= nextAutosaveTime)
    {
        nextAutosaveTime =
            juce::Time::getCurrentTime() +
            juce::RelativeTime::seconds(60);

        projectManager->autosave();
    }
}

void FusionSession::syncTrackControlsToMixer()
{
    // Each track's volume / pan / mute / solo drives the
    // ProfessionalMixer channel of the timeline lane its takes
    // land on (lane index == mixer channel in the integrated
    // path). Tracks with no lane yet have no sounding clips, so
    // there is no channel to drive until their first take lands;
    // the periodic service picks the lane up as soon as it exists.
    for (int i = 0; i < trackManager.getNumTracks(); ++i)
    {
        auto* track = trackManager.getTrackAt(i);

        if (track == nullptr)
            continue;

        const int channel =
            recordingIntegration.getLaneIndexForTrack(
                track->id.toString());

        if (channel < 0 ||
            channel >= ProfessionalMixer::maximumChannels)
            continue;

        professionalMixer.setChannelVolume(channel, track->volume);
        professionalMixer.setChannelPan(channel, track->pan);
        professionalMixer.setChannelMuted(channel, track->muted);
        professionalMixer.setChannelSolo(channel, track->solo);
    }
}

//==============================================================================
// Tracks
//==============================================================================

void FusionSession::addAudioTrack()
{
    const int number = trackManager.getNumTracks() + 1;

    const juce::String name = "Audio " + juce::String(number);

    trackManager.addTrack(TrackType::Audio, name);

    reportStatus("Created " + name);
}

void FusionSession::addMidiTrack()
{
    const int number = trackManager.getNumTracks() + 1;

    const juce::String name = "MIDI " + juce::String(number);

    trackManager.addTrack(TrackType::MIDI, name);

    reportStatus("Created " + name);
}

void FusionSession::addInstrumentTrack()
{
    const int number = trackManager.getNumTracks() + 1;

    const juce::String name = "Instrument " + juce::String(number);

    trackManager.addTrack(TrackType::Instrument, name);

    reportStatus("Created " + name);
}

//==============================================================================
// Session-wide controls
//==============================================================================

void FusionSession::setMasterVolume(double value)
{
    // Step 56: the unified graph owns the master stage - this
    // drives the graph's master volume (the final stage of the
    // audio path), not the Mixer helper's gain, which stays at
    // unity.
    audioEngine.getAudioGraph().setMasterVolume(
        static_cast<float>(value));
}

void FusionSession::setTempo(double bpm)
{
    midiEngine.setTempo(bpm);
    arrangement.setTempo(bpm);

    // The transport is the tempo authority for the integrated
    // audio path.
    transportController.setTempo(bpm);
}

double FusionSession::getTempo() const
{
    return transportController.getTempo();
}

//==============================================================================
// Project
//==============================================================================

bool FusionSession::saveProjectTo(const juce::File& destination)
{
    if (projectManager == nullptr)
        return false;

    if (projectManager->saveProject(destination))
    {
        // A clean save supersedes the recovery file.
        projectManager->deleteRecovery();

        reportStatus("Project saved: " + destination.getFileName());
        return true;
    }

    reportStatus(
        "Project save failed: " + projectManager->getLastError());
    return false;
}

bool FusionSession::openProjectFrom(const juce::File& source)
{
    if (projectManager == nullptr)
        return false;

    pluginRestorer.setAudioConfiguration(
        audioEngine.getSampleRate(),
        audioEngine.getBufferSize());

    if (projectManager->loadProject(source))
    {
        // The loaded clips must reach the playback engine, and
        // the loaded track state the mixer. (Saved plugins come
        // back through the PluginSessionRestorer bound into
        // ProjectManager - Completion Item 3.)
        playbackBridge.rebuildPlaybackClips();
        syncTrackControlsToMixer();

        reportStatus("Project opened: " + source.getFileName());
        reportPluginLoadReport();
        return true;
    }

    reportStatus(
        "Project open failed: " + projectManager->getLastError());
    return false;
}

juce::String FusionSession::getLastProjectError() const
{
    return projectManager != nullptr
        ? projectManager->getLastError()
        : juce::String("No project manager.");
}

bool FusionSession::hasPendingRecovery() const
{
    return projectManager != nullptr && projectManager->hasRecovery();
}

bool FusionSession::loadRecovery()
{
    if (projectManager == nullptr)
        return false;

    pluginRestorer.setAudioConfiguration(
        audioEngine.getSampleRate(),
        audioEngine.getBufferSize());

    if (projectManager->loadRecovery())
    {
        playbackBridge.rebuildPlaybackClips();
        syncTrackControlsToMixer();

        reportStatus("Recovered the autosaved session.");
        reportPluginLoadReport();
        return true;
    }

    reportStatus(
        "Recovery failed: " + projectManager->getLastError());
    return false;
}

void FusionSession::reportPluginLoadReport()
{
    if (projectManager == nullptr ||
        !projectManager->hasPluginLoadReport())
        return;

    const auto summary =
        projectManager->getLastPluginLoadReport().summary();

    if (summary.isNotEmpty())
        reportStatus(summary);
}

void FusionSession::discardRecovery()
{
    if (projectManager != nullptr)
        projectManager->deleteRecovery();

    reportStatus("Discarded the autosaved session.");
}

//==============================================================================
// Render
//==============================================================================

int FusionSession::getNumArrangementRegions() const
{
    return arrangement.getNumRegions();
}

bool FusionSession::renderProjectTo(const juce::File& destination)
{
    reportStatus("Rendering project...");

    // Renders synchronously, as the live window always has; a
    // background render job will be needed for large projects.
    const bool success = renderEngine.renderArrangement(
        arrangement,
        audioEngine.getSampleRate(),
        24,
        destination
    );

    if (success)
    {
        reportStatus("Render completed: " + destination.getFileName());
    }
    else
    {
        reportStatus(
            "Render failed: " + renderEngine.getLastError());
    }

    return success;
}

juce::String FusionSession::getLastRenderError() const
{
    return renderEngine.getLastError();
}

//==============================================================================
// I/O Setup
//==============================================================================

IOConfiguration& FusionSession::getIOConfiguration()
{
    return ioConfiguration;
}

void FusionSession::applyIOConfiguration()
{
    // The dialog edits the model in place (and writes it back to
    // the setup file on every edit); push the result into the
    // engine so the callback's resolved capture and main-output
    // mappings follow it.
    audioEngine.setIOConfiguration(ioConfiguration);

    reportStatus("I/O Setup applied.");
}

//==============================================================================
// Access for the hosting window
//==============================================================================

AudioEngine& FusionSession::getAudioEngine()
{
    return audioEngine;
}

TransportController& FusionSession::getTransportController()
{
    return transportController;
}

TimelineClipArrangement& FusionSession::getTimelineArrangement()
{
    return timelineArrangement;
}

ProfessionalMixer& FusionSession::getProfessionalMixer()
{
    return professionalMixer;
}

TrackManager& FusionSession::getTrackManager()
{
    return trackManager;
}

PluginHost& FusionSession::getPluginHost()
{
    return pluginHost;
}

MIDIInstrumentIntegration& FusionSession::getMidiIntegration()
{
    return midiIntegration;
}

RecordingArrangementIntegration&
FusionSession::getRecordingIntegration()
{
    return recordingIntegration;
}

ProjectManager* FusionSession::getProjectManager()
{
    return projectManager.get();
}

int FusionSession::getDeviceInputChannelCount()
{
    auto* device =
        audioEngine.getDeviceManager().getCurrentAudioDevice();

    if (device == nullptr)
        return 1;

    return juce::jmax(
        1,
        device->getActiveInputChannels().countNumberOfSetBits());
}
