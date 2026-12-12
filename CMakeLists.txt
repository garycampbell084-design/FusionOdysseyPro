cmake_minimum_required(VERSION 3.22)

project(FusionDAW VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(JUCE CONFIG REQUIRED)

# Product renamed to FusionOdysseyPro (Gary, 2026-12-07). The CMake
# target stays "FusionDAW" (internal identifier; artefact folder stays
# FusionDAW_artefacts) - PRODUCT_NAME drives the built app/executable
# name, which is now FusionOdysseyPro (FusionOdysseyPro.exe on Windows).
juce_add_gui_app(FusionDAW
    PRODUCT_NAME "FusionOdysseyPro"
    COMPANY_NAME "Fusion Audio"
    BUNDLE_ID "com.fusionaudio.fusionodysseypro"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/fusion-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/fusion-icon.png"
)

juce_generate_juce_header(FusionDAW)

target_sources(FusionDAW PRIVATE
    Source/Main.cpp
    Source/FusionSession.cpp
    Source/FusionSession.h
    Source/MultitrackRecorder.cpp
    Source/MultitrackRecorder.h
    Source/AudioEngine.cpp
    Source/PluginHost.cpp
    Source/TrackManager.cpp
    Source/MidiEngine.cpp
    Source/Mixer.cpp
    Source/RecordingEngine.cpp
    Source/Arrangement.cpp
    Source/ExportEngine.cpp
    Source/InputMeter.cpp
    Source/WaveformDisplay.cpp
    Source/WaveformTrack.cpp
    Source/WaveformTrackManager.cpp
    Source/ArrangementView.cpp
    Source/TimelineClip.cpp
    Source/TimelineClipManager.cpp
    Source/TimelineClipLane.cpp
    Source/TimelineClipArrangement.cpp
    Source/TimelineRuler.cpp
    Source/TransportController.cpp
    Source/TransportController.h
    Source/AudioPlaybackEngine.cpp
    Source/AudioPlaybackEngine.h
    Source/ArrangementPlaybackBridge.cpp
    Source/ArrangementPlaybackBridge.h
    Source/MIDIPlaybackEngine.cpp
    Source/MIDIPlaybackEngine.h
    Source/PianoRollEditor.cpp
    Source/PianoRollEditor.h
    Source/InstrumentEngine.cpp
    Source/InstrumentEngine.h
    Source/MixerEngine.cpp
    Source/MixerEngine.h
    Source/EffectsEngine.cpp
    Source/EffectsEngine.h
    Source/EqualizerEngine.cpp
    Source/EqualizerEngine.h
    Source/CompressorEngine.cpp
    Source/CompressorEngine.h
    Source/ReverbEngine.cpp
    Source/ReverbEngine.h
    Source/DelayEngine.cpp
    Source/DelayEngine.h
    Source/FilterEngine.cpp
    Source/FilterEngine.h
    Source/ProductionEngines.cpp
    Source/ProductionEngines.h
    Source/SamplerEngine.cpp
    Source/SamplerEngine.h
    Source/FusionSynth.cpp
    Source/FusionSynth.h
    Source/BuiltinSounds.cpp
    Source/BuiltinSounds.h
    Source/ModulationEngine.cpp
    Source/ModulationEngine.h
    Source/GateEngine.cpp
    Source/GateEngine.h
    Source/SaturationEngine.cpp
    Source/SaturationEngine.h
    Source/LimiterEngine.cpp
    Source/LimiterEngine.h
    Source/MeteringEngine.cpp
    Source/MeteringEngine.h
    Source/EffectsRack.cpp
    Source/EffectsRack.h
    Source/AdvancedProduction.cpp
    Source/AdvancedProduction.h
    Source/FusionAudioGraph.cpp
    Source/FusionAudioGraph.h
    Source/FusionLookAndFeel.h
    Source/ProfessionalMixer.cpp
    Source/ProfessionalMixer.h
    Source/AutomationDriver.cpp
    Source/AutomationDriver.h
    Source/MIDIInstrumentIntegration.cpp
    Source/MIDIInstrumentIntegration.h
    Source/RecordingArrangementIntegration.cpp
    Source/RecordingArrangementIntegration.h
    Source/ProjectManager.cpp
    Source/ProjectManager.h
    Source/PluginSessionRestorer.cpp
    Source/PluginSessionRestorer.h
    Source/FusionMainInterface.cpp
    Source/FusionMainInterface.h
    Source/MasteringExportEngine.cpp
    Source/MasteringExportEngine.h
    Source/RenderEngine.cpp
    Source/IOConfiguration.cpp
    Source/IOPathResolver.cpp
    Source/IOConfiguration.h
    Source/IOPathResolver.h
    Source/IOSetupDialog.cpp
    Source/IOSetupDialog.h
)

target_compile_definitions(FusionDAW PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=1
)

target_link_libraries(FusionDAW PRIVATE
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_audio_devices
    juce::juce_gui_extra
    juce::juce_dsp
)

if(WIN32)
    target_compile_definitions(FusionDAW PRIVATE
        FUSION_WINDOWS=1
    )
endif()

if(APPLE)
    target_compile_definitions(FusionDAW PRIVATE
        FUSION_MACOS=1
    )
endif()

option(FUSION_BUILD_TESTS "Build FusionOdysseyPro tests" OFF)
if(FUSION_BUILD_TESTS)
    include(CTest)
    enable_testing()
    juce_add_console_app(FusionDAWRecordingTests PRODUCT_NAME "FusionOdysseyPro Recording Tests")
    juce_generate_juce_header(FusionDAWRecordingTests)
    target_sources(FusionDAWRecordingTests PRIVATE
        Tests/RecordingEngineTests.cpp
        Source/RecordingEngine.cpp
        Source/AudioEngine.cpp
        Source/MultitrackRecorder.cpp
        Source/IOConfiguration.cpp
        Source/IOPathResolver.cpp
        Source/AudioPlaybackEngine.cpp
        Source/Mixer.cpp
        Source/FusionAudioGraph.cpp
        # Core Integration: AudioEngine's integrated path binds
        # these, so the recording target links them too.
        Source/ProfessionalMixer.cpp
        Source/MixerEngine.cpp
        Source/EffectsEngine.cpp
        Source/EqualizerEngine.cpp
        Source/ProductionEngines.cpp
        Source/MIDIInstrumentIntegration.cpp
        Source/MIDIPlaybackEngine.cpp
        Source/SamplerEngine.cpp
        Source/FusionSynth.cpp
        Source/InstrumentEngine.cpp
        Source/AdvancedProduction.cpp
        Source/PianoRollEditor.cpp
        Source/TransportController.cpp
        Source/AutomationDriver.cpp
    )
    target_include_directories(FusionDAWRecordingTests PRIVATE Source)
    target_compile_definitions(FusionDAWRecordingTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1)
    target_link_libraries(FusionDAWRecordingTests PRIVATE juce::juce_audio_basics juce::juce_audio_formats juce::juce_audio_devices juce::juce_audio_processors juce::juce_audio_utils juce::juce_gui_extra juce::juce_dsp)
    add_test(NAME RecordingEngineTests COMMAND FusionDAWRecordingTests)

    juce_add_console_app(FusionDAWIntegrationTests PRODUCT_NAME "FusionOdysseyPro Integration Tests")
    juce_generate_juce_header(FusionDAWIntegrationTests)
    target_sources(FusionDAWIntegrationTests PRIVATE
        Tests/IntegrationTests.cpp
        Source/FusionAudioGraph.cpp
        Source/ProfessionalMixer.cpp
        Source/MixerEngine.cpp
        Source/EffectsEngine.cpp
        Source/MIDIInstrumentIntegration.cpp
        Source/MIDIPlaybackEngine.cpp
        Source/ProductionEngines.cpp
        Source/SamplerEngine.cpp
        Source/FusionSynth.cpp
        Source/BuiltinSounds.cpp
        Source/ModulationEngine.cpp
        Source/GateEngine.cpp
        Source/SaturationEngine.cpp
        Source/LimiterEngine.cpp
        Source/MeteringEngine.cpp
        Source/EffectsRack.cpp
        Source/AdvancedProduction.cpp
        Source/ProjectManager.cpp
        Source/PluginSessionRestorer.cpp
        Source/TrackManager.cpp
        Source/TimelineClipManager.cpp
        Source/TimelineClip.cpp
        Source/WaveformDisplay.cpp
        Source/TimelineClipLane.cpp
        Source/TimelineClipArrangement.cpp
        Source/TimelineRuler.cpp
        Source/Arrangement.cpp
        Source/MasteringExportEngine.cpp
        Source/RenderEngine.cpp
        Source/ExportEngine.cpp
        Source/RecordingArrangementIntegration.cpp
        Source/IOConfiguration.cpp
        Source/IOPathResolver.cpp
        Source/AudioEngine.cpp
        Source/MultitrackRecorder.cpp
        Source/Mixer.cpp
        Source/EqualizerEngine.cpp
        Source/ArrangementPlaybackBridge.cpp
        Source/AudioPlaybackEngine.cpp
        Source/RecordingEngine.cpp
        Source/PluginHost.cpp
        Source/InstrumentEngine.cpp
        Source/PianoRollEditor.cpp
        Source/TransportController.cpp
        Source/AutomationDriver.cpp
    )
    target_include_directories(FusionDAWIntegrationTests PRIVATE Source)
    target_compile_definitions(FusionDAWIntegrationTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_PLUGINHOST_VST3=1
        JUCE_PLUGINHOST_AU=1
    )
    target_link_libraries(FusionDAWIntegrationTests PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_audio_devices
        juce::juce_gui_extra
        juce::juce_dsp
    )
    add_test(NAME IntegrationTests COMMAND FusionDAWIntegrationTests)

    # Audio Engine pass (Step 53 AudioPerformanceTests): the
    # integrated callback path under a representative session -
    # per-block time vs the real-time budget with a dropout
    # counter, and a ten-minute stability render.
    juce_add_console_app(FusionDAWPerformanceTests PRODUCT_NAME "FusionOdysseyPro Performance Tests")
    juce_generate_juce_header(FusionDAWPerformanceTests)
    target_sources(FusionDAWPerformanceTests PRIVATE
        Tests/PerformanceTests.cpp
        Source/FusionAudioGraph.cpp
        Source/ProfessionalMixer.cpp
        Source/MixerEngine.cpp
        Source/EffectsEngine.cpp
        Source/MIDIInstrumentIntegration.cpp
        Source/MIDIPlaybackEngine.cpp
        Source/ProductionEngines.cpp
        Source/SamplerEngine.cpp
        Source/FusionSynth.cpp
        Source/BuiltinSounds.cpp
        Source/ModulationEngine.cpp
        Source/GateEngine.cpp
        Source/SaturationEngine.cpp
        Source/LimiterEngine.cpp
        Source/MeteringEngine.cpp
        Source/EffectsRack.cpp
        Source/AdvancedProduction.cpp
        Source/ProjectManager.cpp
        Source/PluginSessionRestorer.cpp
        Source/TrackManager.cpp
        Source/TimelineClipManager.cpp
        Source/TimelineClip.cpp
        Source/WaveformDisplay.cpp
        Source/TimelineClipLane.cpp
        Source/TimelineClipArrangement.cpp
        Source/TimelineRuler.cpp
        Source/Arrangement.cpp
        Source/MasteringExportEngine.cpp
        Source/RenderEngine.cpp
        Source/ExportEngine.cpp
        Source/RecordingArrangementIntegration.cpp
        Source/IOConfiguration.cpp
        Source/IOPathResolver.cpp
        Source/AudioEngine.cpp
        Source/MultitrackRecorder.cpp
        Source/Mixer.cpp
        Source/EqualizerEngine.cpp
        Source/ArrangementPlaybackBridge.cpp
        Source/AudioPlaybackEngine.cpp
        Source/RecordingEngine.cpp
        Source/PluginHost.cpp
        Source/InstrumentEngine.cpp
        Source/PianoRollEditor.cpp
        Source/TransportController.cpp
        Source/AutomationDriver.cpp
    )
    target_include_directories(FusionDAWPerformanceTests PRIVATE Source)
    target_compile_definitions(FusionDAWPerformanceTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_PLUGINHOST_VST3=1
        JUCE_PLUGINHOST_AU=1
    )
    target_link_libraries(FusionDAWPerformanceTests PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_audio_devices
        juce::juce_gui_extra
        juce::juce_dsp
    )
    add_test(NAME PerformanceTests COMMAND FusionDAWPerformanceTests)
endif()
