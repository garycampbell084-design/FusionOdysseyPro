//==============================================================================
// FusionDAW - Integration tests (Step 53)
//
// Headless tests for the Step 47-52 integration modules. No audio
// device is used. Follows the expect() pattern of
// RecordingEngineTests.cpp: every failure prints a message and the
// process exits non-zero if anything failed.
//==============================================================================

#include "FusionAudioGraph.h"
#include "ProfessionalMixer.h"
#include "MIDIInstrumentIntegration.h"
#include "ProjectManager.h"
#include "MasteringExportEngine.h"
#include "RecordingArrangementIntegration.h"
#include "SamplerEngine.h"
#include "FusionSynth.h"
#include "BuiltinSounds.h"
#include "ModulationEngine.h"
#include "GateEngine.h"
#include "SaturationEngine.h"
#include "LimiterEngine.h"
#include "MeteringEngine.h"
#include "EffectsRack.h"
#include "IOConfiguration.h"
#include "IOPathResolver.h"
#include "AudioEngine.h"
#include "Mixer.h"
#include "EffectsEngine.h"
#include "EqualizerEngine.h"
#include "MIDIPlaybackEngine.h"
#include "TransportController.h"
#include "AutomationDriver.h"
#include "RecordingEngine.h"
#include "MultitrackRecorder.h"
#include "PluginSessionRestorer.h"

#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>

namespace
{
    int failures = 0;

    void expect(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    bool near(float a, float b, float tolerance = 0.01f)
    {
        return std::abs(a - b) <= tolerance;
    }

    juce::File writeSineWav(
        const juce::String& fileName,
        double seconds,
        double frequency,
        float amplitude,
        double sampleRate = 48000.0)
    {
        const auto file = juce::File::getSpecialLocation(
            juce::File::tempDirectory).getChildFile(fileName);

        file.deleteFile();

        const int numSamples =
            static_cast<int>(seconds * sampleRate);

        juce::AudioBuffer<float> buffer(2, numSamples);

        for (int i = 0; i < numSamples; ++i)
        {
            const float value = amplitude * static_cast<float>(
                std::sin(2.0 * juce::MathConstants<double>::pi *
                         frequency * i / sampleRate));

            buffer.setSample(0, i, value);
            buffer.setSample(1, i, value);
        }

        juce::WavAudioFormat format;

        std::unique_ptr<juce::OutputStream> stream =
            file.createOutputStream();

        if (stream == nullptr)
            return {};

        juce::AudioFormatWriterOptions options =
            juce::AudioFormatWriterOptions()
                .withSampleRate(sampleRate)
                .withNumChannels(2)
                .withBitsPerSample(24);

        auto writer = format.createWriterFor(stream, options);

        if (writer == nullptr)
            return {};

        writer->writeFromAudioSampleBuffer(
            buffer, 0, buffer.getNumSamples());

        writer.reset();

        return file;
    }

    float bufferPeak(const juce::AudioBuffer<float>& buffer)
    {
        float peak = 0.0f;

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            peak = juce::jmax(
                peak,
                buffer.getMagnitude(
                    ch, 0, buffer.getNumSamples()));
        }

        return peak;
    }

    void fillSine(juce::AudioBuffer<float>& buffer,
                  double frequency, float amplitude,
                  double sampleRate, int startSample)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                buffer.setSample(
                    ch, i,
                    amplitude * static_cast<float>(std::sin(
                        2.0 * juce::MathConstants<double>::pi *
                        frequency * (startSample + i) / sampleRate)));
            }
        }
    }

    //==========================================================================
    void testAudioGraph()
    {
        FusionAudioGraph graph;
        graph.prepare(48000.0, 512, 2);
        expect(graph.isPrepared(), "Graph should be prepared");

        juce::AudioBuffer<float> buffer(2, 256);
        juce::MidiBuffer midi;

        // Silence in, silence out.
        buffer.clear();
        graph.setPlaying(true);
        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.0f),
               "Graph must pass silence as silence");
        expect(near(graph.getOutputPeak(), 0.0f),
               "Graph output peak must be 0 for silence");

        // Constant 0.5 at unity gain.
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                buffer.setSample(ch, i, 0.5f);

        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.5f),
               "Graph at unity gain must pass 0.5 through");
        expect(near(graph.getOutputPeak(), 0.5f),
               "Graph output peak must read 0.5");
        expect(near(graph.getInputPeak(), 0.5f),
               "Graph input peak must read 0.5");

        // Master volume 0.5 halves the signal.
        graph.setMasterVolume(0.5f);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                buffer.setSample(ch, i, 0.5f);

        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.25f),
               "Graph master 0.5 must halve 0.5 to 0.25");

        // Stopped graph clears the buffer.
        graph.setPlaying(false);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                buffer.setSample(ch, i, 0.5f);

        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.0f),
               "Stopped graph must clear the buffer");

        graph.release();
    }

    //==========================================================================
    void testProfessionalMixer()
    {
        // Two channels of 0.25 sum to 0.5.
        {
            ProfessionalMixer mixer;
            expect(mixer.prepare(48000.0, 512, 2),
                   "ProfessionalMixer must prepare");

            juce::AudioBuffer<float> ch0(2, 256), ch1(2, 256);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                {
                    ch0.setSample(ch, i, 0.25f);
                    ch1.setSample(ch, i, 0.25f);
                }

            juce::AudioBuffer<float> out(2, 256);

            mixer.beginBlock(256);
            mixer.processChannel(0, ch0, 256);
            mixer.processChannel(1, ch1, 256);
            mixer.finishBlock(out, 256);

            expect(near(bufferPeak(out), 0.5f),
                   "Two 0.25 channels must sum to a 0.5 peak");
            expect(near(mixer.getMasterPeak(), 0.5f),
                   "Mixer master peak must read 0.5");
        }

        // A muted channel contributes nothing.
        {
            ProfessionalMixer mixer;
            mixer.prepare(48000.0, 512, 2);
            mixer.setChannelMuted(1, true);

            juce::AudioBuffer<float> ch0(2, 256), ch1(2, 256);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                {
                    ch0.setSample(ch, i, 0.25f);
                    ch1.setSample(ch, i, 0.25f);
                }

            juce::AudioBuffer<float> out(2, 256);

            mixer.beginBlock(256);
            mixer.processChannel(0, ch0, 256);
            mixer.processChannel(1, ch1, 256);
            mixer.finishBlock(out, 256);

            expect(near(bufferPeak(out), 0.25f),
                   "Muted channel must not reach the master");
        }

        // A unity send returns the channel a second time.
        {
            ProfessionalMixer mixer;
            mixer.prepare(48000.0, 512, 2);
            mixer.setSendLevel(0, 0, 1.0f);
            expect(near(mixer.getSendLevel(0, 0), 1.0f),
                   "Send level must read back");

            juce::AudioBuffer<float> ch0(2, 256);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                    ch0.setSample(ch, i, 0.25f);

            juce::AudioBuffer<float> out(2, 256);

            mixer.beginBlock(256);
            mixer.processChannel(0, ch0, 256);
            mixer.finishBlock(out, 256);

            expect(near(bufferPeak(out), 0.5f),
                   "Direct 0.25 plus unity send return must be 0.5");
        }

        // Insert chain management.
        {
            ProfessionalMixer mixer;
            mixer.prepare(48000.0, 512, 2);

            expect(mixer.addChannelEffect(
                       0, EffectsEngine::EffectType::Compressor),
                   "Adding a compressor insert must succeed");
            expect(mixer.getChannelEffectCount(0) == 1,
                   "Channel must report one insert");
            expect(!mixer.addChannelEffect(
                        0, EffectsEngine::EffectType::ThirdPartyPlugin),
                   "Third-party inserts must be refused by EffectsEngine");
            expect(mixer.getLastError().isNotEmpty(),
                   "A refused insert must leave an error message");
        }
    }

    //==========================================================================
    void testMidiRouting()
    {
        MIDIInstrumentIntegration integration;
        integration.prepare(48000.0, 512);
        integration.setDrumsEnabled(false);
        integration.setSamplerEnabled(false);

        MIDIRoutingEngine::Route route;
        route.inputChannel = 0;   // any
        route.outputChannel = 2;
        route.transposeSemitones = 12;
        route.velocityScale = 100;

        expect(integration.getRoutingEngine().setRoute(0, route),
               "Setting a MIDI route must succeed");

        juce::MidiBuffer input;
        input.addEvent(
            juce::MidiMessage::noteOn(
                1, 60, static_cast<juce::uint8>(100)),
            0);

        juce::AudioBuffer<float> audio(2, 512);
        juce::MidiBuffer output;

        integration.processBlock(audio, input, output);

        bool found = false;
        int noteNumber = -1, channel = -1, velocity = -1;

        for (const auto metadata : output)
        {
            const auto message = metadata.getMessage();

            if (message.isNoteOn())
            {
                found = true;
                noteNumber = message.getNoteNumber();
                channel = message.getChannel();
                velocity = message.getVelocity();
            }
        }

        expect(found, "Routed output must contain the note");
        expect(noteNumber == 72,
               "Transpose +12 must turn note 60 into 72");
        expect(channel == 2,
               "Route must move the note to channel 2");
        expect(std::abs(velocity - 100) <= 1,
               "Unity velocity scale must keep velocity 100");

        // Global velocity scale halves the velocity.
        integration.getRoutingEngine().setVelocityScale(0.5f);

        juce::MidiBuffer output2;
        integration.processBlock(audio, input, output2);

        int scaledVelocity = -1;

        for (const auto metadata : output2)
        {
            const auto message = metadata.getMessage();

            if (message.isNoteOn())
                scaledVelocity = message.getVelocity();
        }

        expect(std::abs(scaledVelocity - 50) <= 2,
               "Velocity scale 0.5 must halve velocity 100 to 50");
    }

    //==========================================================================
    void testProjectManager()
    {
        const auto wavFile = writeSineWav(
            "FusionProjectTest.wav", 1.0, 440.0, 0.5f);

        expect(wavFile.existsAsFile(),
               "Test WAV fixture must be written");

        TrackManager trackManager;
        TimelineClipManager clipManager;
        MixerEngine mixerEngine;
        Arrangement arrangement;
        PluginHost pluginHost;

        ProjectManager project(
            trackManager, clipManager, mixerEngine,
            arrangement, pluginHost);

        project.setProjectName("Round Trip Test");
        arrangement.setTempo(132.0);
        arrangement.setTimeSignature(3, 4);

        auto& track = trackManager.addTrack(
            TrackType::Audio, "Vox");
        track.volume = 0.8f;
        track.pan = -0.25f;
        track.muted = true;
        track.armed = true;
        track.colour = juce::Colours::red;
        const auto trackId = track.id;

        mixerEngine.setMasterVolume(1.25f);
        mixerEngine.setTrackVolume(0, 0.75f);
        mixerEngine.setTrackPan(0, -0.5f);
        mixerEngine.setTrackMuted(0, true);
        mixerEngine.setTrackOutputBus(0, 3);
        mixerEngine.setSendLevel(0, 2, 0.6f);

        auto* clip = clipManager.addAudioClip("Vox Take");
        expect(clip != nullptr, "Clip must be created");
        expect(clip->loadAudioFile(wavFile),
               "Clip must load the test WAV");
        clip->setStartTime(1.5);
        clip->setDuration(2.5);
        clip->setSourceOffset(0.25);
        clip->setClipGain(0.9f);
        clip->setMuted(true);
        clip->setClipColour(juce::Colours::orange);
        clip->setFadeIn(0.1);
        clip->setFadeOut(0.2);

        juce::TemporaryFile projectFile(".fusionproj");

        expect(project.saveProject(projectFile.getFile()),
               "Project save must succeed");

        // Scramble everything, then load and compare.
        trackManager.clearTracks();
        clipManager.removeAllClips();
        arrangement.setTempo(90.0);
        arrangement.setTimeSignature(4, 4);
        mixerEngine.setMasterVolume(0.5f);
        mixerEngine.setTrackVolume(0, 0.1f);
        mixerEngine.setTrackPan(0, 0.0f);
        mixerEngine.setTrackMuted(0, false);
        mixerEngine.setTrackOutputBus(0, -1);
        mixerEngine.setSendLevel(0, 2, 0.0f);
        project.setProjectName("Scrambled");

        expect(project.loadProject(projectFile.getFile()),
               "Project load must succeed");

        expect(project.getProjectName() == "Round Trip Test",
               "Project name must round-trip");
        expect(near((float) arrangement.getTempo(), 132.0f),
               "Tempo must round-trip");
        expect(arrangement.getTimeSignatureNumerator() == 3 &&
               arrangement.getTimeSignatureDenominator() == 4,
               "Time signature must round-trip");

        expect(trackManager.getNumTracks() == 1,
               "One track must round-trip");

        if (trackManager.getNumTracks() == 1)
        {
            const auto* loaded = trackManager.getTrackAt(0);

            expect(loaded->name == "Vox",
                   "Track name must round-trip");
            expect(loaded->id == trackId,
                   "Track id must round-trip");
            expect(near(loaded->volume, 0.8f),
                   "Track volume must round-trip");
            expect(near(loaded->pan, -0.25f),
                   "Track pan must round-trip");
            expect(loaded->muted && loaded->armed,
                   "Track mute/arm must round-trip");
            expect(loaded->colour == juce::Colours::red,
                   "Track colour must round-trip");
        }

        expect(clipManager.getNumClips() == 1,
               "One clip must round-trip");

        if (clipManager.getNumClips() == 1)
        {
            auto* loaded = clipManager.getClipByIndex(0);

            expect(near((float) loaded->getStartTime(), 1.5f),
                   "Clip start must round-trip");
            expect(near((float) loaded->getDuration(), 2.5f),
                   "Clip duration must round-trip");
            expect(near((float) loaded->getSourceOffset(), 0.25f),
                   "Clip offset must round-trip");
            expect(near(loaded->getClipGain(), 0.9f),
                   "Clip gain must round-trip");
            expect(loaded->isMuted(),
                   "Clip mute must round-trip");
            expect(loaded->getClipColour() == juce::Colours::orange,
                   "Clip colour must round-trip");
            expect(near((float) loaded->getFadeIn(), 0.1f),
                   "Clip fade-in must round-trip");
            expect(near((float) loaded->getFadeOut(), 0.2f),
                   "Clip fade-out must round-trip");
            expect(loaded->getSourceFile() == wavFile,
                   "Clip source file must round-trip");
        }

        expect(near(mixerEngine.getTrackVolume(0), 0.75f),
               "Mixer track volume must round-trip");
        expect(near(mixerEngine.getTrackPan(0), -0.5f),
               "Mixer track pan must round-trip");
        expect(mixerEngine.isTrackMuted(0),
               "Mixer track mute must round-trip");
        expect(near(mixerEngine.getMasterVolume(), 1.25f),
               "Mixer master volume must round-trip");
        expect(near(mixerEngine.getSendLevel(0, 2), 0.6f),
               "Mixer send level must round-trip");
        expect(mixerEngine.getTrackOutputBus(0) == 3,
               "Mixer output bus must round-trip");

        // Autosave / recovery.
        juce::TemporaryFile recoveryFile(".fusionproj");
        project.setRecoveryFile(recoveryFile.getFile());
        project.deleteRecovery();
        expect(!project.hasRecovery(),
               "Recovery must start absent");
        expect(project.autosave(), "Autosave must succeed");
        expect(project.hasRecovery(),
               "Recovery must exist after autosave");

        project.setProjectName("Changed After Autosave");
        expect(project.loadRecovery(), "Recovery load must succeed");
        expect(project.getProjectName() == "Round Trip Test",
               "Recovery must restore the autosaved project");

        project.deleteRecovery();
        wavFile.deleteFile();
    }

    //==========================================================================
    void testMasteringExport()
    {
        const auto sourceFile = writeSineWav(
            "FusionExportSource.wav", 1.0, 440.0, 0.5f);

        expect(sourceFile.existsAsFile(),
               "Export source fixture must exist");

        Arrangement arrangement;
        arrangement.setTempo(120.0);

        const auto regionId = arrangement.addAudioRegion(
            juce::Uuid(), "Sine", sourceFile, 0.0, 2.0);

        expect(regionId != juce::Uuid::null(),
               "Audio region must be added");

        MasteringExportEngine exporter;

        // Mix export: 2 beats at 120 BPM = 1 second at 48 kHz.
        juce::TemporaryFile mixFile(".wav");
        mixFile.getFile().deleteFile();

        expect(exporter.exportMix(
                   arrangement, mixFile.getFile(), 48000.0, 24),
               "Mix export must succeed");

        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::AudioFormatReader> reader(
            wavFormat.createReaderFor(
                mixFile.getFile().createInputStream().release(),
                true));

        expect(reader != nullptr, "Exported mix must be readable");
        if (reader != nullptr)
        {
            expect(std::abs(
                       (double) reader->lengthInSamples - 48000.0) < 256.0,
                   "Exported mix must be about one second long");
            expect(near((float) reader->sampleRate, 48000.0f),
                   "Exported mix must be at 48 kHz");

            juce::AudioBuffer<float> content(
                2, (int) reader->lengthInSamples);
            reader->read(&content, 0,
                         (int) reader->lengthInSamples,
                         0, true, true);
            expect(bufferPeak(content) > 0.4f,
                   "Exported mix must contain the sine");
            reader.reset();
        }

        // Ceiling: +12 dB of gain on a 0.5 sine must be clamped.
        exporter.setMasterGainDb(12.0);

        juce::TemporaryFile hotFile(".wav");
        hotFile.getFile().deleteFile();

        expect(exporter.exportMix(
                   arrangement, hotFile.getFile(), 48000.0, 24),
               "Hot mix export must succeed");

        reader.reset(wavFormat.createReaderFor(
            hotFile.getFile().createInputStream().release(), true));

        if (reader != nullptr)
        {
            juce::AudioBuffer<float> content(
                2, (int) reader->lengthInSamples);
            reader->read(&content, 0,
                         (int) reader->lengthInSamples,
                         0, true, true);

            const float peak = bufferPeak(content);
            expect(peak <= 0.97f && peak > 0.9f,
                   "Master ceiling must clamp the hot mix near -0.3 dB");
            reader.reset();
        }
        else
        {
            expect(false, "Hot mix must be readable");
        }

        exporter.setMasterGainDb(0.0);

        // Stems: one track, one stem file.
        const auto stemDir = juce::File::getSpecialLocation(
            juce::File::tempDirectory)
            .getChildFile("FusionStemsTest");
        stemDir.deleteRecursively();

        juce::StringArray stems;
        expect(exporter.exportStems(
                   arrangement, stemDir, stems, 48000.0, 24),
               "Stem export must succeed");
        expect(stems.size() == 1,
               "One track must produce one stem");
        if (stems.size() == 1)
            expect(juce::File(stems[0]).existsAsFile(),
                   "The stem file must exist");

        stemDir.deleteRecursively();

        // MIDI export: beats become ticks at 480 TPQ.
        juce::MidiMessageSequence sequence;
        auto noteOn = juce::MidiMessage::noteOn(
            1, 60, (juce::uint8) 100);
        noteOn.setTimeStamp(0.0);
        auto noteOff = juce::MidiMessage::noteOff(1, 60);
        noteOff.setTimeStamp(1.0);
        sequence.addEvent(noteOn);
        sequence.addEvent(noteOff);
        sequence.sort();

        juce::TemporaryFile midiFile(".mid");
        midiFile.getFile().deleteFile();

        expect(exporter.exportMidiFile(
                   sequence, 120.0, midiFile.getFile()),
               "MIDI export must succeed");

        juce::MidiFile readBack;
        auto stream = midiFile.getFile().createInputStream();
        expect(stream != nullptr && readBack.readFrom(*stream),
               "Exported MIDI must be readable");
        expect(readBack.getTimeFormat() == 480,
               "MIDI file must use 480 ticks per quarter note");

        if (readBack.getNumTracks() > 0)
        {
            const auto* track = readBack.getTrack(0);
            bool sawTempo = false;
            bool sawNoteOnAtZero = false;
            bool sawNoteOffAt480 = false;

            for (int i = 0; i < track->getNumEvents(); ++i)
            {
                const auto* event = track->getEventPointer(i);
                const auto& message = event->message;

                if (message.isTempoMetaEvent())
                    sawTempo = true;

                if (message.isNoteOn() &&
                    message.getTimeStamp() == 0.0)
                    sawNoteOnAtZero = true;

                if (message.isNoteOff() &&
                    message.getTimeStamp() == 480.0)
                    sawNoteOffAt480 = true;
            }

            expect(sawTempo, "MIDI file must carry a tempo event");
            expect(sawNoteOnAtZero,
                   "Note on at beat 0 must land on tick 0");
            expect(sawNoteOffAt480,
                   "Note off at beat 1 must land on tick 480");
        }

        // MP3: either ffmpeg exists and it converts, or it refuses
        // with a clear error. Both are correct behaviour.
        juce::TemporaryFile mp3File(".mp3");
        mp3File.getFile().deleteFile();

        if (exporter.exportMP3(
                arrangement, mp3File.getFile(), 48000.0))
        {
            std::cout << "MP3 export: ffmpeg found, conversion OK\n";
            expect(mp3File.getFile().getSize() > 0,
                   "Converted MP3 must not be empty");
        }
        else
        {
            std::cout << "MP3 export: refused - "
                      << exporter.getLastError() << '\n';
            expect(exporter.getLastError().isNotEmpty(),
                   "Refused MP3 export must explain itself");
        }

        sourceFile.deleteFile();
    }

    //==========================================================================
    void testSampler()
    {
        const auto sampleFile = writeSineWav(
            "FusionSamplerTest.wav", 0.5, 440.0, 0.5f);

        expect(sampleFile.existsAsFile(),
               "Sampler fixture must exist");

        SamplerEngine sampler;
        sampler.prepare(48000.0, 512, 2);

        expect(sampler.loadSample(sampleFile, 60),
               "Sampler must load the WAV");
        expect(sampler.getSampleCount() == 1,
               "Sampler must report one sample");

        juce::MidiBuffer midi;
        midi.addEvent(
            juce::MidiMessage::noteOn(
                1, 60, (juce::uint8) 127),
            0);

        juce::AudioBuffer<float> output(2, 512);
        sampler.processBlock(output, midi);

        expect(bufferPeak(output) > 0.1f,
               "A triggered sampler voice must not be silent");

        sampleFile.deleteFile();
    }

    //==========================================================================
    void testRecordingArrangement()
    {
        RecordingEngine recordingEngine;
        AdvancedRecordingManager recordingManager;
        CompingEngine compingEngine;
        TimelineClipArrangement arrangementView;
        AudioPlaybackEngine playbackEngine;

        expect(playbackEngine.initialize(48000.0, 512, 2),
               "Playback engine must initialise");

        ArrangementPlaybackBridge bridge(
            playbackEngine, arrangementView);

        RecordingArrangementIntegration integration(
            recordingEngine, recordingManager, compingEngine,
            arrangementView, bridge);

        const auto takeFile = writeSineWav(
            "FusionTake1.wav", 1.0, 440.0, 0.5f);
        const auto take2File = writeSineWav(
            "FusionTake2.wav", 1.0, 550.0, 0.5f);

        const auto takeId = integration.recordTakeFinished(
            takeFile, "track-vox", 2.0, 1.0);

        expect(takeId.isNotEmpty(),
               "A finished take must be registered");
        expect(integration.getTakeCount("track-vox") == 1,
               "The manager must hold one take");
        expect(integration.getSegmentCount() == 1,
               "One comp segment must be created");
        expect(arrangementView.getNumLanes() == 1,
               "One lane must be created for the track");
        expect(arrangementView.getClipManager().getNumClips() == 1,
               "One timeline clip must be created");
        expect(integration.getLoadedPlaybackClipCount() == 1,
               "The playback bridge must load the clip");

        if (arrangementView.getClipManager().getNumClips() == 1)
        {
            auto* clip =
                arrangementView.getClipManager().getClipByIndex(0);

            expect(near((float) clip->getStartTime(), 2.0f),
                   "The take clip must start at 2 seconds");
            expect(near((float) clip->getDuration(), 1.0f),
                   "The take clip must last 1 second");
        }

        // A second take, then comping back to the first.
        const auto take2Id = integration.recordTakeFinished(
            take2File, "track-vox", 2.0, 1.0);

        expect(take2Id.isNotEmpty(),
               "A second take must be registered");
        expect(integration.getTakeCount("track-vox") == 2,
               "The manager must hold two takes");
        expect(integration.getSegmentCount() == 2,
               "Two takes must give two comp segments");

        expect(integration.selectTake(takeId),
               "Selecting the first take must succeed");
        expect(integration.getSegmentCount() == 1,
               "Comping must leave one segment for the track");

        auto* trackClip = arrangementView.getClipManager().getClip(
            integration.getClipIdForTrack("track-vox"));

        expect(trackClip != nullptr,
               "The track's clip must be findable");
        if (trackClip != nullptr)
        {
            expect(trackClip->getSourceFile() == takeFile,
                   "The clip must point at the selected take");
        }

        // Punch range forwards to the manager.
        integration.setPunchIn(1.0);
        integration.setPunchOut(3.0);
        integration.enablePunchRecording(true);
        expect(integration.isPunchActive(2.0),
               "Punch must be active inside the range");
        expect(!integration.isPunchActive(4.0),
               "Punch must be inactive outside the range");

        takeFile.deleteFile();
        take2File.deleteFile();
    }

    //==========================================================================
    void testBuiltinSynth()
    {
        const juce::MidiBuffer emptyMidi;

        // Every preset must render non-silent output from a note.
        FusionSynth synth;
        synth.prepare(48000.0, 512, 2);
        synth.setVolume(0.9f);

        const FusionSynth::Preset presets[] = {
            FusionSynth::Preset::Keys,
            FusionSynth::Preset::Bass,
            FusionSynth::Preset::Pad,
            FusionSynth::Preset::Lead,
            FusionSynth::Preset::Pluck
        };

        for (auto preset : presets)
        {
            synth.setPreset(preset);
            expect(synth.getPreset() == preset,
                   "Synth preset must stick");

            juce::MidiBuffer noteOn;
            noteOn.addEvent(
                juce::MidiMessage::noteOn(
                    1, 60, (juce::uint8) 100),
                0);

            juce::AudioBuffer<float> buffer(2, 512);
            float peak = 0.0f;

            for (int block = 0; block < 10; ++block)
            {
                buffer.clear();
                synth.processBlock(
                    buffer, block == 0 ? noteOn : emptyMidi);
                peak = juce::jmax(peak, bufferPeak(buffer));
            }

            expect(peak > 0.01f,
                   "Every synth preset must produce sound");

            synth.allNotesOff();

            for (int block = 0; block < 250; ++block)
            {
                buffer.clear();
                synth.processBlock(buffer, emptyMidi);
            }
        }

        // Additive contract: the synth adds into the buffer, it
        // does not replace what is already there.
        {
            synth.setPreset(FusionSynth::Preset::Keys);

            juce::AudioBuffer<float> buffer(2, 512);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 512; ++i)
                    buffer.setSample(ch, i, 0.25f);

            juce::MidiBuffer noteOn;
            noteOn.addEvent(
                juce::MidiMessage::noteOn(
                    1, 60, (juce::uint8) 100),
                0);

            synth.processBlock(buffer, noteOn);

            expect(bufferPeak(buffer) > 0.3f,
                   "Synth must add into the buffer, not clear it");

            synth.allNotesOff();
        }

        // Note-off: the envelope must decay away.
        {
            FusionSynth decaySynth;
            decaySynth.prepare(48000.0, 512, 2);
            decaySynth.setPreset(FusionSynth::Preset::Keys);

            juce::MidiBuffer noteOn;
            noteOn.addEvent(
                juce::MidiMessage::noteOn(
                    1, 60, (juce::uint8) 110),
                0);

            juce::AudioBuffer<float> buffer(2, 512);
            float peak = 0.0f;

            for (int block = 0; block < 6; ++block)
            {
                buffer.clear();
                decaySynth.processBlock(
                    buffer, block == 0 ? noteOn : emptyMidi);
                peak = juce::jmax(peak, bufferPeak(buffer));
            }

            expect(peak > 0.05f,
                   "Synth note must sound before note-off");

            juce::MidiBuffer noteOff;
            noteOff.addEvent(
                juce::MidiMessage::noteOff(1, 60), 0);

            float lastPeak = 0.0f;

            for (int block = 0; block < 80; ++block)
            {
                buffer.clear();
                decaySynth.processBlock(
                    buffer, block == 0 ? noteOff : emptyMidi);
                lastPeak = bufferPeak(buffer);
            }

            expect(lastPeak < 0.005f,
                   "Synth note must decay to silence after note-off");
        }

        // The synth as a MIDIInstrumentIntegration sound source.
        {
            FusionSynth hookSynth;
            MIDIInstrumentIntegration integration;
            integration.prepare(48000.0, 512);

            MIDIRoutingEngine::Route route;
            route.inputChannel = 0;
            route.outputChannel = 1;
            expect(integration.getRoutingEngine().setRoute(
                       0, route),
                   "Routing must accept the pass-through route");

            integration.setBuiltinSynth(&hookSynth);
            expect(integration.getBuiltinSynth() == &hookSynth,
                   "Integration must hold the synth pointer");
            integration.setSynthEnabled(true);

            juce::MidiBuffer midiIn, midiOut;
            midiIn.addEvent(
                juce::MidiMessage::noteOn(
                    1, 64, (juce::uint8) 110),
                0);

            juce::AudioBuffer<float> audio(2, 512);
            integration.processBlock(audio, midiIn, midiOut);

            expect(bufferPeak(audio) > 0.01f,
                   "Synth must sound through the integration path");
        }
    }

    //==========================================================================
    void testBuiltinSounds()
    {
        const auto folder = juce::File::getSpecialLocation(
            juce::File::tempDirectory).getChildFile("FusionKitTest");

        folder.deleteRecursively();

        BuiltinSounds sounds;
        juce::String error;

        expect(sounds.generateKit(folder, error),
               "Kit generation must succeed");

        juce::AudioFormatManager formats;
        formats.registerBasicFormats();

        for (const auto& name : BuiltinSounds::getKitFileNames())
        {
            const auto file = folder.getChildFile(name);

            expect(file.existsAsFile(), "Kit file must exist");

            std::unique_ptr<juce::AudioFormatReader> reader(
                formats.createReaderFor(file));

            expect(reader != nullptr &&
                   reader->lengthInSamples > 0,
                   "Kit file must re-read with non-zero length");

            if (reader != nullptr)
            {
                juce::AudioBuffer<float> content(
                    1, static_cast<int>(reader->lengthInSamples));

                reader->read(&content, 0, content.getNumSamples(),
                             0, true, false);

                expect(bufferPeak(content) > 0.05f,
                       "Kit file must not be silent");
            }
        }

        SamplerEngine sampler;
        sampler.prepare(48000.0, 512, 2);

        expect(sounds.loadKitIntoSampler(sampler, folder) >= 5,
               "At least the five drum pieces must load");
        expect(sounds.loadMelodicsIntoSampler(sampler, folder) == 2,
               "Both melodic one-shots must load");
        expect(sampler.getSampleCount() == 7,
               "Sampler must hold the whole kit");

        juce::MidiBuffer midi;
        midi.addEvent(
            juce::MidiMessage::noteOn(1, 36, (juce::uint8) 127), 0);

        juce::AudioBuffer<float> output(2, 512);
        sampler.processBlock(output, midi);

        expect(bufferPeak(output) > 0.05f,
               "A triggered kick must produce sampler output");

        folder.deleteRecursively();
    }

    //==========================================================================
    void testModulation()
    {
        const ModulationEngine::Mode modes[] = {
            ModulationEngine::Mode::Chorus,
            ModulationEngine::Mode::Flanger,
            ModulationEngine::Mode::Phaser
        };

        for (auto mode : modes)
        {
            ModulationEngine engine;
            expect(engine.prepare(48000.0, 512, 2),
                   "Modulation engine must prepare");

            engine.setMode(mode);
            engine.setRate(1.0f);
            engine.setDepth(0.6f);
            engine.setMix(0.5f);

            juce::AudioBuffer<float> buffer(2, 512);
            juce::AudioBuffer<float> reference(2, 512);

            float peak = 0.0f;
            bool differs = false;

            for (int block = 0; block < 40; ++block)
            {
                fillSine(buffer, 440.0, 0.5f, 48000.0, block * 512);
                reference.makeCopyOf(buffer);

                engine.processBlock(buffer);

                peak = juce::jmax(peak, bufferPeak(buffer));

                if (std::abs(buffer.getSample(0, 256) -
                             reference.getSample(0, 256)) > 0.01f)
                    differs = true;
            }

            expect(peak > 0.1f,
                   "Modulation must pass signal in every mode");
            expect(differs,
                   "Modulation must change the signal in every mode");
        }
    }

    //==========================================================================
    void testGate()
    {
        GateEngine gate;
        expect(gate.prepare(48000.0, 512, 2),
               "Gate must prepare");

        gate.setThreshold(-20.0f);
        gate.setRatio(10.0f);
        gate.setRange(-80.0f);
        gate.setHold(0.0f);
        gate.setRelease(50.0f);

        juce::AudioBuffer<float> buffer(2, 512);

        // Below-threshold signal must be gated down hard.
        float lastPeak = 0.0f;

        for (int block = 0; block < 60; ++block)
        {
            fillSine(buffer, 440.0, 0.005f, 48000.0, block * 512);
            gate.processBlock(buffer);
            lastPeak = bufferPeak(buffer);
        }

        expect(lastPeak < 0.002f,
               "Gate must silence a below-threshold signal");
        expect(gate.getGainReductionDb() < -10.0f,
               "Gate must report real gain reduction while closed");

        // Above-threshold signal must pass at full level.
        for (int block = 0; block < 10; ++block)
        {
            fillSine(buffer, 440.0, 0.5f, 48000.0, block * 512);
            gate.processBlock(buffer);
            lastPeak = bufferPeak(buffer);
        }

        expect(lastPeak > 0.45f,
               "Gate must pass an above-threshold signal");
    }

    //==========================================================================
    void testSaturation()
    {
        SaturationEngine saturation;
        expect(saturation.prepare(48000.0, 512, 2),
               "Saturation must prepare");

        saturation.setMix(1.0f);
        saturation.setTone(1.0f);
        saturation.setOutputLevel(0.0f);
        saturation.setDrive(24.0f);

        const SaturationEngine::Mode modes[] = {
            SaturationEngine::Mode::Tape,
            SaturationEngine::Mode::Tube,
            SaturationEngine::Mode::Drive
        };

        for (auto mode : modes)
        {
            saturation.setMode(mode);
            saturation.reset();

            juce::AudioBuffer<float> buffer(2, 512);
            float peak = 0.0f;

            for (int block = 0; block < 6; ++block)
            {
                fillSine(buffer, 440.0, 0.5f, 48000.0,
                         block * 512);
                saturation.processBlock(buffer);
                peak = juce::jmax(peak, bufferPeak(buffer));
            }

            expect(peak > 0.55f,
                   "Driven saturation must raise the level");
            expect(peak <= 1.05f,
                   "Saturation output must stay bounded");
        }

        // Mix at zero must be the dry signal.
        saturation.setMix(0.0f);

        juce::AudioBuffer<float> buffer(2, 512);
        fillSine(buffer, 440.0, 0.5f, 48000.0, 0);
        saturation.processBlock(buffer);

        expect(near(bufferPeak(buffer), 0.5f, 0.02f),
               "Zero mix must pass the dry signal");
    }

    //==========================================================================
    void testLimiter()
    {
        LimiterEngine limiter;
        expect(limiter.prepare(48000.0, 512, 2),
               "Limiter must prepare");

        limiter.setCeiling(-0.3f);
        limiter.setRelease(100.0f);
        limiter.setLookahead(2.0f);

        juce::AudioBuffer<float> buffer(2, 512);
        float peak = 0.0f;

        for (int block = 0; block < 100; ++block)
        {
            fillSine(buffer, 440.0, 2.0f, 48000.0, block * 512);
            limiter.processBlock(buffer);
            peak = juce::jmax(peak, bufferPeak(buffer));
        }

        const float ceiling = juce::Decibels::decibelsToGain(-0.3f);

        expect(peak <= ceiling + 0.005f,
               "Limiter must cap a hot signal at the ceiling");
        expect(limiter.getGainReductionDb() < -3.0f,
               "Limiter must report gain reduction on a hot signal");

        // A quiet signal passes at its own level.
        LimiterEngine quietLimiter;
        quietLimiter.prepare(48000.0, 512, 2);
        quietLimiter.setCeiling(-0.3f);

        float quietPeak = 0.0f;

        for (int block = 0; block < 50; ++block)
        {
            fillSine(buffer, 440.0, 0.5f, 48000.0, block * 512);
            quietLimiter.processBlock(buffer);

            if (block >= 10)
                quietPeak = juce::jmax(
                    quietPeak, bufferPeak(buffer));
        }

        expect(near(quietPeak, 0.5f, 0.02f),
               "Limiter must pass a quiet signal unchanged");
    }

    //==========================================================================
    void testMetering()
    {
        MeteringEngine metering;
        expect(metering.prepare(48000.0, 512, 2),
               "Metering must prepare");

        juce::AudioBuffer<float> buffer(2, 512);

        for (int block = 0; block < 120; ++block)
        {
            fillSine(buffer, 440.0, 0.5f, 48000.0, block * 512);
            metering.processBlock(buffer);
        }

        expect(near(metering.getPeakDb(0), -6.02f, 0.3f),
               "Metering peak must read a 0.5 sine at -6 dB");
        expect(near(metering.getRmsDb(0), -9.03f, 0.6f),
               "Metering RMS must read a 0.5 sine at -9 dB");
        expect(std::isfinite(metering.getMomentaryLufs()) &&
               near(metering.getMomentaryLufs(), -9.7f, 3.5f),
               "Momentary LUFS must be sane for a 440 Hz sine");
        expect(std::isfinite(metering.getIntegratedLufs()) &&
               near(metering.getIntegratedLufs(), -9.7f, 3.5f),
               "Integrated LUFS must be sane for a 440 Hz sine");
        expect(metering.getAnalysedSeconds() > 1.0,
               "Metering must track analysed time");
    }

    //==========================================================================
    void testEffectsRack()
    {
        EffectsRack rack;
        expect(rack.prepare(48000.0, 512, 2),
               "Effects rack must prepare");

        rack.setSlotEnabled(EffectsRack::Slot::InsertChain, false);
        rack.setSlotEnabled(EffectsRack::Slot::Modulation, false);

        rack.getSaturation().setDrive(24.0f);
        rack.getSaturation().setOutputLevel(12.0f);
        rack.getSaturation().setMix(1.0f);
        rack.getSaturation().setTone(1.0f);
        rack.getLimiter().setCeiling(-0.3f);

        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buffer(2, 512);

        float peak = 0.0f;

        for (int block = 0; block < 60; ++block)
        {
            fillSine(buffer, 440.0, 0.9f, 48000.0, block * 512);
            rack.processBlock(buffer, midi);
            peak = juce::jmax(peak, bufferPeak(buffer));
        }

        const float ceiling = juce::Decibels::decibelsToGain(-0.3f);

        expect(peak <= ceiling + 0.005f,
               "Rack limiter slot must cap the rack output");

        // With the limiter slot off, the driven saturation must
        // be free to exceed the ceiling - proving the slot
        // switch really gates the stage.
        rack.setSlotEnabled(EffectsRack::Slot::Limiter, false);
        peak = 0.0f;

        for (int block = 0; block < 20; ++block)
        {
            fillSine(buffer, 440.0, 0.9f, 48000.0, block * 512);
            rack.processBlock(buffer, midi);
            peak = juce::jmax(peak, bufferPeak(buffer));
        }

        expect(peak > 1.5f,
               "Disabling the limiter slot must uncap the output");
    }

    //==========================================================================
    void testIOConfiguration()
    {
        IOConfiguration io;

        // Defaults: a stereo main out at channel 0, active.
        expect(io.getNumInputs() == 3, "Default setup has 3 inputs");
        expect(io.getNumOutputs() == 2, "Default setup has 2 outputs");
        expect(io.getNumBuses() == 2, "Default setup has 2 buses");

        const auto inPair = io.getInput(0);
        expect(inPair.name == "In 1-2" && inPair.isStereo()
                   && inPair.deviceChannel == 0 && inPair.active,
               "Default first input is the active stereo pair at ch 0");

        const int mainOutIndex = io.findOutputIndex("Main Out");
        expect(mainOutIndex >= 0, "Default setup has a Main Out path");

        const auto mainOut = io.getOutput(mainOutIndex);
        expect(mainOut.isStereo() && mainOut.deviceChannel == 0
                   && mainOut.active,
               "Main Out is stereo at channel 0 and active");

        // Rename, with duplicate-name rejection inside the list.
        expect(io.renameInput(0, "Mic Pair"),
               "Renaming an input succeeds");
        expect(io.getInput(0).name == "Mic Pair",
               "The rename is stored");
        expect(!io.renameInput(1, "Mic Pair"),
               "Renaming to an existing name in the list is rejected");
        expect(io.getInput(1).name == "In 1",
               "A rejected rename changes nothing");
        expect(!io.renameInput(1, "  "),
               "Renaming to an empty name is rejected");
        expect(io.renameOutput(0, "Mic Pair"),
               "The same name in a different list is allowed");

        // Add / remove, with validation.
        IOConfiguration::Path extra;
        extra.name = "In 3";
        extra.format = IOConfiguration::PathFormat::Mono;
        extra.deviceChannel = 2;
        extra.active = true;

        expect(io.addInput(extra), "Adding a valid input succeeds");
        expect(io.getNumInputs() == 4, "The input count grows");
        expect(!io.addInput(extra),
               "Adding a duplicate name is rejected");

        IOConfiguration::Path badChannel = extra;
        badChannel.name = "In 4";
        badChannel.deviceChannel = -1;
        expect(!io.addInput(badChannel),
               "A negative device channel is rejected");

        expect(io.setInputActive(3, false)
                   && !io.getInput(3).active,
               "A path can be switched inactive");
        expect(io.setInputChannel(3, 5)
                   && io.getInput(3).deviceChannel == 5,
               "A path channel can be changed");
        expect(!io.setInputChannel(3, -2),
               "A negative channel change is rejected");

        expect(io.removeInput(3), "Removing a path succeeds");
        expect(io.getNumInputs() == 3, "The input count shrinks back");
        expect(!io.removeInput(9), "Removing a bad index is rejected");

        // Buses are independent of the device lists and channels.
        const int inputsBefore = io.getNumInputs();
        const int outputsBefore = io.getNumOutputs();

        IOConfiguration::Path bus;
        bus.name = "Bus 5-6";
        bus.format = IOConfiguration::PathFormat::Stereo;
        bus.deviceChannel = -1;
        bus.active = true;

        expect(io.addBus(bus), "Adding a bus succeeds");
        expect(io.getNumBuses() == 3, "The bus count grows");
        expect(io.getNumInputs() == inputsBefore
                   && io.getNumOutputs() == outputsBefore,
               "Adding a bus leaves the device lists untouched");
        expect(io.setBusChannel(0, 7),
               "Storing a channel value on a bus is harmless");
        expect(io.getInput(0).deviceChannel == 0
                   && io.getOutput(0).deviceChannel == 0,
               "Bus edits never touch device path channels");

        // Save -> load round-trip preserves everything.
        expect(io.renameBus(0, "Drum Bus"), "Renaming a bus succeeds");
        expect(io.setOutputActive(mainOutIndex, false),
               "Main Out can be switched inactive");

        const auto file = juce::File::getSpecialLocation(
            juce::File::tempDirectory).getChildFile(
            "FusionIOTest.xml");
        file.deleteFile();

        expect(io.saveToFile(file), "Saving the I/O setup succeeds");

        IOConfiguration loaded;
        loaded.resetToDefaults();
        expect(loaded.loadFromFile(file),
               "Loading the I/O setup succeeds");

        expect(loaded.getNumInputs() == io.getNumInputs()
                   && loaded.getNumOutputs() == io.getNumOutputs()
                   && loaded.getNumBuses() == io.getNumBuses(),
               "Round-trip preserves the path counts");

        bool pathsMatch = true;

        for (int i = 0; i < io.getNumInputs(); ++i)
        {
            const auto a = io.getInput(i);
            const auto b = loaded.getInput(i);
            pathsMatch = pathsMatch && a.name == b.name
                         && a.format == b.format
                         && a.deviceChannel == b.deviceChannel
                         && a.active == b.active;
        }

        for (int i = 0; i < io.getNumOutputs(); ++i)
        {
            const auto a = io.getOutput(i);
            const auto b = loaded.getOutput(i);
            pathsMatch = pathsMatch && a.name == b.name
                         && a.format == b.format
                         && a.deviceChannel == b.deviceChannel
                         && a.active == b.active;
        }

        for (int i = 0; i < io.getNumBuses(); ++i)
        {
            const auto a = io.getBus(i);
            const auto b = loaded.getBus(i);
            pathsMatch = pathsMatch && a.name == b.name
                         && a.format == b.format
                         && a.deviceChannel == b.deviceChannel
                         && a.active == b.active;
        }

        expect(pathsMatch,
               "Round-trip preserves names, formats, channels and "
               "active flags in all three lists");
        expect(!loaded.getOutput(mainOutIndex).active,
               "An inactive flag survives the round-trip");
        expect(loaded.getBus(0).name == "Drum Bus",
               "A bus rename survives the round-trip");

        // ValueTree round-trip and the default file location.
        IOConfiguration fromTree;
        expect(fromTree.fromValueTree(io.toValueTree()),
               "The ValueTree round-trip succeeds");
        expect(fromTree.getInput(0).name == io.getInput(0).name,
               "The ValueTree round-trip preserves names");
        expect(IOConfiguration::getDefaultIOSetupFile()
                   .getFileName() == "IOSetup.xml",
               "The default setup file is IOSetup.xml");

        file.deleteFile();
    }

    //==========================================================================
    // Step 56: a processor that applies a fixed gain and records
    // how it was prepared.
    class GainProcessor : public juce::AudioProcessor
    {
    public:
        explicit GainProcessor(float gainToApply)
            : juce::AudioProcessor(
                BusesProperties()
                    .withInput(
                        "Input",
                        juce::AudioChannelSet::stereo(), true)
                    .withOutput(
                        "Output",
                        juce::AudioChannelSet::stereo(), true)),
              gain(gainToApply)
        {
        }

        const juce::String getName() const override
        {
            return "Step 56 Gain Test";
        }

        void prepareToPlay(
            double sampleRate, int) override
        {
            ++prepareCount;
            preparedSampleRate = sampleRate;
        }

        void releaseResources() override {}

        void processBlock(
            juce::AudioBuffer<float>& buffer,
            juce::MidiBuffer&) override
        {
            buffer.applyGain(gain);
        }

        bool hasEditor() const override { return false; }

        juce::AudioProcessorEditor* createEditor() override
        {
            return nullptr;
        }

        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }

        double getTailLengthSeconds() const override
        {
            return 0.0;
        }

        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram(int) override {}

        const juce::String getProgramName(int) override
        {
            return "Default";
        }

        void changeProgramName(
            int, const juce::String&) override {}

        void getStateInformation(juce::MemoryBlock&) override {}
        void setStateInformation(const void*, int) override {}

        bool isBusesLayoutSupported(
            const BusesLayout& layouts) const override
        {
            const auto out = layouts.getMainOutputChannelSet();

            return out == juce::AudioChannelSet::stereo()
                || out == juce::AudioChannelSet::mono();
        }

        std::atomic<int> prepareCount { 0 };
        double preparedSampleRate = 0.0;
        float gain;
    };

    void fillConstant(juce::AudioBuffer<float>& buffer, float value)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.setSample(ch, i, value);
    }

    //==========================================================================
    void testGraphProcessorContract()
    {
        FusionAudioGraph graph;
        juce::AudioBuffer<float> buffer(2, 256);
        juce::MidiBuffer midi;

        // Install while UNPREPARED: accepted, stored, and
        // prepared by prepare().
        auto* first = new GainProcessor(0.5f);
        expect(graph.setProcessor(
                   std::unique_ptr<juce::AudioProcessor>(first)),
               "Install before prepare must be accepted");
        expect(first->prepareCount.load() == 0,
               "Unprepared graph must not prepare the processor yet");

        graph.prepare(48000.0, 512, 2);
        expect(first->prepareCount.load() == 1,
               "prepare() must prepare the installed processor");
        expect(near((float) first->preparedSampleRate, 48000.0f),
               "Processor must be prepared at the graph sample rate");

        graph.setPlaying(true);
        fillConstant(buffer, 0.5f);
        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.25f),
               "Installed processor must process the block (0.5 x 0.5)");

        // Install while PREPARED (transport stopped): accepted
        // and prepared synchronously - the Step 56 fix.
        graph.setPlaying(false);

        auto* second = new GainProcessor(0.25f);
        expect(graph.setProcessor(
                   std::unique_ptr<juce::AudioProcessor>(second)),
               "Install while prepared must be accepted");
        expect(second->prepareCount.load() == 1,
               "Install while prepared must prepare synchronously");
        expect(graph.getProcessor() != nullptr,
               "Graph must report the installed processor");

        graph.setPlaying(true);
        fillConstant(buffer, 0.5f);
        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.125f),
               "Replacement processor must process (0.5 x 0.25)");

        // Install while PLAYING: refused, current processor kept.
        auto* third = new GainProcessor(0.1f);
        std::unique_ptr<juce::AudioProcessor> thirdOwned(third);
        expect(!graph.setProcessor(std::move(thirdOwned)),
               "Install while playing must be refused");
        expect(graph.getProcessor() != nullptr
                   && static_cast<GainProcessor*>(
                          graph.getProcessor().get())->gain == 0.25f,
               "A refused install must keep the current processor");

        fillConstant(buffer, 0.5f);
        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.125f),
               "Signal must still use the kept processor");

        // Uninstall: back to clean passthrough.
        graph.setPlaying(false);
        expect(graph.setProcessor(nullptr),
               "Uninstall while prepared must be accepted");
        expect(graph.getProcessor() == nullptr,
               "Graph must report no processor after uninstall");

        graph.setPlaying(true);
        fillConstant(buffer, 0.5f);
        graph.processBlock(buffer, midi);
        expect(near(bufferPeak(buffer), 0.5f),
               "Uninstalled graph must pass the signal through");

        graph.release();
    }

    //==========================================================================
    // Step 56: the smallest possible AudioIODevice - just enough
    // for AudioEngine::audioDeviceAboutToStart.
    class FakeAudioDevice : public juce::AudioIODevice
    {
    public:
        FakeAudioDevice()
            : juce::AudioIODevice("Step 56 Fake Device", "Fake")
        {
        }

        juce::StringArray getOutputChannelNames() override
        {
            return { "Out 1", "Out 2" };
        }

        juce::StringArray getInputChannelNames() override
        {
            return { "In 1", "In 2" };
        }

        juce::Array<double> getAvailableSampleRates() override
        {
            return { 48000.0 };
        }

        juce::Array<int> getAvailableBufferSizes() override
        {
            return { 512 };
        }

        int getDefaultBufferSize() override { return 512; }

        juce::String open(const juce::BigInteger&,
                          const juce::BigInteger&,
                          double, int) override
        {
            return {};   // empty string = opened successfully
        }

        void close() override {}
        bool isOpen() override { return true; }
        void start(juce::AudioIODeviceCallback*) override {}
        void stop() override {}
        bool isPlaying() override { return false; }
        juce::String getLastError() override { return {}; }
        int getCurrentBufferSizeSamples() override { return 512; }
        double getCurrentSampleRate() override { return 48000.0; }
        int getCurrentBitDepth() override { return 24; }

        juce::BigInteger getActiveOutputChannels() const override
        {
            juce::BigInteger bits;
            bits.setBit(0);
            bits.setBit(1);
            return bits;
        }

        juce::BigInteger getActiveInputChannels() const override
        {
            juce::BigInteger bits;
            bits.setBit(0);
            bits.setBit(1);
            return bits;
        }

        int getOutputLatencyInSamples() override { return 0; }
        int getInputLatencyInSamples() override { return 0; }
    };

    //==========================================================================
    void testEngineGraphPath()
    {
        const auto clipFile = writeSineWav(
            "FusionEnginePath.wav", 1.0, 440.0, 0.5f);

        expect(clipFile.existsAsFile(),
               "Engine-path fixture must exist");

        AudioPlaybackEngine playback;
        expect(playback.initialize(48000.0, 512, 2),
               "Playback engine must initialise");
        expect(playback.addAudioClip(clipFile, 0.0, 0.0, 1.0),
               "Playback engine must accept the clip");
        playback.startPlayback();

        Mixer mixer;
        AudioEngine engine;
        engine.setPlaybackEngine(&playback);
        engine.setMixer(&mixer);

        FakeAudioDevice device;
        engine.audioDeviceAboutToStart(&device);

        expect(engine.getAudioGraph().isPrepared(),
               "Device start must prepare the graph");
        expect(near(engine.getAudioGraph().getMasterVolume(), 1.0f),
               "Graph master must start at unity");

        std::array<float, 512> in0 {}, in1 {}, out0 {}, out1 {};
        const float* inputs[2] = { in0.data(), in1.data() };
        float* outputs[2] = { out0.data(), out1.data() };
        juce::AudioIODeviceCallbackContext context {};

        auto runCallback = [&]() {
            out0.fill(0.0f);
            out1.fill(0.0f);

            engine.audioDeviceIOCallbackWithContext(
                inputs, 2, outputs, 2, 512, context);

            float peak = 0.0f;

            for (auto value : out0)
                peak = juce::jmax(peak, std::abs(value));

            for (auto value : out1)
                peak = juce::jmax(peak, std::abs(value));

            return peak;
        };

        engine.startPlayback();

        const float unityPeak = runCallback();
        expect(unityPeak > 0.3f,
               "A signal must pass through the graph in the engine path");
        expect(near(engine.getAudioGraph().getOutputPeak(),
                    unityPeak, 0.02f),
               "The graph output meter must read the engine output");

        engine.getAudioGraph().setMasterVolume(0.5f);
        playback.setPlaybackPosition(0.0);

        const float halfPeak = runCallback();
        expect(halfPeak > 0.1f && halfPeak < unityPeak * 0.75f,
               "Graph master 0.5 must roughly halve the engine output");

        engine.getAudioGraph().setMasterMuted(true);
        playback.setPlaybackPosition(0.0);
        expect(near(runCallback(), 0.0f),
               "Graph mute must silence the engine output");

        engine.getAudioGraph().setMasterMuted(false);
        engine.getAudioGraph().setMasterVolume(1.0f);
        engine.stopPlayback();
        engine.audioDeviceStopped();

        clipFile.deleteFile();
    }

    //==========================================================================
    // Audio Engine pass: a four-channel fake device for the I/O
    // consumption tests (the Step 56 device is stereo only).
    class FakeAudioDevice4 : public juce::AudioIODevice
    {
    public:
        FakeAudioDevice4()
            : juce::AudioIODevice("Audio Engine Fake Device 4", "Fake")
        {
        }

        juce::StringArray getOutputChannelNames() override
        {
            return { "Out 1", "Out 2", "Out 3", "Out 4" };
        }

        juce::StringArray getInputChannelNames() override
        {
            return { "In 1", "In 2", "In 3", "In 4" };
        }

        juce::Array<double> getAvailableSampleRates() override
        {
            return { 48000.0 };
        }

        juce::Array<int> getAvailableBufferSizes() override
        {
            return { 512 };
        }

        int getDefaultBufferSize() override { return 512; }

        juce::String open(const juce::BigInteger&,
                          const juce::BigInteger&,
                          double, int) override
        {
            return {};
        }

        void close() override {}
        bool isOpen() override { return true; }
        void start(juce::AudioIODeviceCallback*) override {}
        void stop() override {}
        bool isPlaying() override { return false; }
        juce::String getLastError() override { return {}; }
        int getCurrentBufferSizeSamples() override { return 512; }
        double getCurrentSampleRate() override { return 48000.0; }
        int getCurrentBitDepth() override { return 24; }

        juce::BigInteger getActiveOutputChannels() const override
        {
            juce::BigInteger bits;
            bits.setBit(0);
            bits.setBit(1);
            bits.setBit(2);
            bits.setBit(3);
            return bits;
        }

        juce::BigInteger getActiveInputChannels() const override
        {
            juce::BigInteger bits;
            bits.setBit(0);
            bits.setBit(1);
            bits.setBit(2);
            bits.setBit(3);
            return bits;
        }

        int getOutputLatencyInSamples() override { return 0; }
        int getInputLatencyInSamples() override { return 0; }
    };

    //==========================================================================
    // Audio Engine pass (audit item 1): IOPathResolver resolution
    // rules, and AudioEngine consuming them - a custom mono input
    // path on device channel 2 captures channel 2's signal (not
    // channel 1's), a main output path on channels 3-4 receives
    // the mix (channels 1-2 stay silent), and the factory default
    // configuration reproduces the legacy stereo capture exactly.
    void testIOPathResolverConsumption()
    {
        // --- Resolver rules, no engine involved.
        {
            IOPathResolver resolver;

            expect(! resolver.isConfigured(),
                   "IO: resolver must start unconfigured");
            expect(resolver.getCaptureChannelCount() == 0,
                   "IO: unconfigured resolver captures nothing");

            resolver.setConfiguration(IOConfiguration{});

            expect(resolver.isConfigured(),
                   "IO: resolver must report configured");
            expect(resolver.getCaptureChannelCount() == 2,
                   "IO: default capture must hold two channels");
            expect(resolver.getCaptureDeviceChannel(0) == 0 &&
                   resolver.getCaptureDeviceChannel(1) == 1,
                   "IO: default capture must be device channels "
                   "{0, 1} - the legacy behaviour");
            expect(resolver.getMainOutputFirstChannel() == 0 &&
                   resolver.getMainOutputChannelCount() == 2,
                   "IO: default main output must be stereo at "
                   "channel 0");

            int first = -1, count = 0;

            expect(resolver.resolveInputPath("In 2", first, count) &&
                   first == 1 && count == 1,
                   "IO: 'In 2' must resolve to mono channel 1");
            expect(resolver.resolveInputPath("In 1-2", first, count) &&
                   first == 0 && count == 2,
                   "IO: 'In 1-2' must resolve to stereo channel 0");
            expect(resolver.resolveOutputPath("Main Out", first, count) &&
                   first == 0 && count == 2,
                   "IO: 'Main Out' must resolve to stereo channel 0");
            expect(! resolver.resolveInputPath("No Such Path", first, count),
                   "IO: unknown input names must not resolve");
        }

        // --- Engine capture from a custom path on channel 2.
        IOConfiguration customCapture;

        for (int i = 0; i < customCapture.getNumInputs(); ++i)
            customCapture.setInputActive(i, false);

        IOConfiguration::Path ch3;
        ch3.name = "Ch 3";
        ch3.format = IOConfiguration::PathFormat::Mono;
        ch3.deviceChannel = 2;
        ch3.active = true;

        expect(customCapture.addInput(ch3),
               "IO: the custom input path must be accepted");

        RecordingEngine recorder;
        AudioEngine engine;
        engine.setRecordingEngine(&recorder);
        engine.setIOConfiguration(customCapture);

        FakeAudioDevice4 device;
        engine.audioDeviceAboutToStart(&device);

        expect(engine.getRecordingChannelCount() == 1,
               "IO: engine must report the resolved capture count");

        const auto takeFile = juce::File::getSpecialLocation(
            juce::File::tempDirectory)
            .getChildFile("FusionIOCapture.wav");
        takeFile.deleteFile();

        expect(recorder.startRecording(
                   takeFile, 48000.0, engine.getRecordingChannelCount()),
               "IO: mapped recording must start");
        engine.startRecording();

        std::array<float, 512> in0 {}, in1 {}, in2 {}, in3 {};
        std::array<float, 512> out0 {}, out1 {}, out2 {}, out3 {};
        const float* inputs[4] = { in0.data(), in1.data(),
                                   in2.data(), in3.data() };
        float* outputs[4] = { out0.data(), out1.data(),
                              out2.data(), out3.data() };
        juce::AudioIODeviceCallbackContext context {};

        double phase1 = 0.0, phase2 = 0.0;

        for (int block = 0; block < 8; ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                // Channel 1 (index 1): loud 880 Hz decoy.
                in1[(size_t) i] = 0.9f * (float) std::sin(phase1);
                phase1 += 2.0 * juce::MathConstants<double>::pi
                              * 880.0 / 48000.0;

                // Channel 2 (index 2): the path's signal, a
                // quieter 220 Hz sine.
                in2[(size_t) i] = 0.3f * (float) std::sin(phase2);
                phase2 += 2.0 * juce::MathConstants<double>::pi
                              * 220.0 / 48000.0;
            }

            engine.audioDeviceIOCallbackWithContext(
                inputs, 4, outputs, 4, 512, context);
        }

        engine.stopRecording();
        recorder.stopRecording();

        expect(! recorder.hasWriteError(),
               "IO: mapped capture must not flag a write error");
        expect(takeFile.existsAsFile(),
               "IO: the mapped take file must exist");

        {
            juce::WavAudioFormat wavFormat;
            std::unique_ptr<juce::AudioFormatReader> reader(
                wavFormat.createReaderFor(
                    takeFile.createInputStream().release(), true));

            expect(reader != nullptr, "IO: the take must be readable");

            if (reader != nullptr)
            {
                expect(reader->numChannels == 1,
                       "IO: the take must hold exactly the one "
                       "mapped channel");

                const int length = (int) reader->lengthInSamples;
                expect(length >= 2048,
                       "IO: the take must hold the recorded blocks");

                juce::AudioBuffer<float> data(1, length);
                reader->read(&data, 0, length, 0, true, false);

                float peak = 0.0f;
                int crossings = 0;

                for (int i = 0; i < length; ++i)
                {
                    const float value = data.getSample(0, i);
                    peak = juce::jmax(peak, std::abs(value));

                    if (i > 0 &&
                        (data.getSample(0, i - 1) < 0.0f) != (value < 0.0f))
                        ++crossings;
                }

                expect(peak > 0.24f && peak < 0.36f,
                       "IO: the take must carry channel 2's 0.3 "
                       "signal, not channel 1's 0.9");
                expect(crossings > 25 && crossings < 55,
                       "IO: the take must be the 220 Hz signal "
                       "(~37 crossings), not the 880 Hz decoy");
            }
        }

        takeFile.deleteFile();

        // --- Engine playback onto a main path at channels 3-4.
        IOConfiguration customOutput;

        for (int i = 0; i < customOutput.getNumOutputs(); ++i)
            customOutput.setOutputActive(i, false);

        IOConfiguration::Path monitors;
        monitors.name = "Monitors";
        monitors.format = IOConfiguration::PathFormat::Stereo;
        monitors.deviceChannel = 2;
        monitors.active = true;

        expect(customOutput.addOutput(monitors),
               "IO: the custom output path must be accepted");

        engine.audioDeviceStopped();

        AudioPlaybackEngine playback;
        expect(playback.initialize(48000.0, 512, 2),
               "IO: playback engine must initialise");

        const auto clipFile = writeSineWav(
            "FusionIOMap.wav", 1.0, 440.0, 0.5f);
        expect(playback.addAudioClip(clipFile, 0.0, 0.0, 1.0),
               "IO: the clip must load");
        playback.startPlayback();

        Mixer outputMixer;
        engine.setPlaybackEngine(&playback);
        engine.setMixer(&outputMixer);
        engine.setIOConfiguration(customOutput);
        engine.audioDeviceAboutToStart(&device);

        engine.startPlayback();

        float peak0 = 0.0f, peak1 = 0.0f, peak2 = 0.0f, peak3 = 0.0f;

        for (int block = 0; block < 4; ++block)
        {
            out0.fill(0.0f);
            out1.fill(0.0f);
            out2.fill(0.0f);
            out3.fill(0.0f);

            engine.audioDeviceIOCallbackWithContext(
                inputs, 4, outputs, 4, 512, context);

            for (auto value : out0) peak0 = juce::jmax(peak0, std::abs(value));
            for (auto value : out1) peak1 = juce::jmax(peak1, std::abs(value));
            for (auto value : out2) peak2 = juce::jmax(peak2, std::abs(value));
            for (auto value : out3) peak3 = juce::jmax(peak3, std::abs(value));
        }

        engine.stopPlayback();

        expect(near(peak0, 0.0f) && near(peak1, 0.0f),
               "IO: device channels 1-2 must stay silent when "
               "the main path sits on channels 3-4");
        expect(peak2 > 0.3f && peak3 > 0.3f,
               "IO: the mix must land on the main path's "
               "channels 3-4");

        engine.audioDeviceStopped();
        clipFile.deleteFile();

        // --- Factory defaults reproduce the legacy stereo capture.
        {
            RecordingEngine defaultRecorder;
            AudioEngine defaultEngine;
            defaultEngine.setRecordingEngine(&defaultRecorder);
            defaultEngine.setIOConfiguration(IOConfiguration{});

            FakeAudioDevice stereoDevice;
            defaultEngine.audioDeviceAboutToStart(&stereoDevice);

            expect(defaultEngine.getRecordingChannelCount() == 2,
                   "IO: defaults must report the legacy two "
                   "capture channels");

            const auto defaultTake = juce::File::getSpecialLocation(
                juce::File::tempDirectory)
                .getChildFile("FusionIODefault.wav");
            defaultTake.deleteFile();

            expect(defaultRecorder.startRecording(
                       defaultTake, 48000.0,
                       defaultEngine.getRecordingChannelCount()),
                   "IO: default recording must start");
            defaultEngine.startRecording();

            std::array<float, 512> dIn0 {}, dIn1 {}, dOut0 {}, dOut1 {};
            const float* dInputs[2] = { dIn0.data(), dIn1.data() };
            float* dOutputs[2] = { dOut0.data(), dOut1.data() };
            juce::AudioIODeviceCallbackContext dContext {};

            double leftPhase = 0.0, rightPhase = 0.0;

            for (int block = 0; block < 4; ++block)
            {
                for (int i = 0; i < 512; ++i)
                {
                    dIn0[(size_t) i] =
                        0.4f * (float) std::sin(leftPhase);
                    leftPhase += 2.0 * juce::MathConstants<double>::pi
                                     * 440.0 / 48000.0;
                    dIn1[(size_t) i] =
                        0.6f * (float) std::sin(rightPhase);
                    rightPhase += 2.0 * juce::MathConstants<double>::pi
                                      * 440.0 / 48000.0;
                }

                defaultEngine.audioDeviceIOCallbackWithContext(
                    dInputs, 2, dOutputs, 2, 512, dContext);
            }

            defaultEngine.stopRecording();
            defaultRecorder.stopRecording();
            defaultEngine.audioDeviceStopped();

            expect(! defaultRecorder.hasWriteError(),
                   "IO: default capture must not flag a write error");

            juce::WavAudioFormat wavFormat;
            std::unique_ptr<juce::AudioFormatReader> reader(
                wavFormat.createReaderFor(
                    defaultTake.createInputStream().release(), true));

            expect(reader != nullptr,
                   "IO: the default take must be readable");

            if (reader != nullptr)
            {
                expect(reader->numChannels == 2,
                       "IO: the default take must be stereo");

                const int length = (int) reader->lengthInSamples;
                juce::AudioBuffer<float> data(2, length);
                reader->read(&data, 0, length, 0, true, true);

                expect(near(data.getMagnitude(0, 0, length), 0.4f, 0.05f),
                       "IO: default capture channel 1 must be the "
                       "device's channel 1 (0.4)");
                expect(near(data.getMagnitude(1, 0, length), 0.6f, 0.05f),
                       "IO: default capture channel 2 must be the "
                       "device's channel 2 (0.6)");
            }

            defaultTake.deleteFile();
        }
    }

    //==========================================================================
    void testEffectsChainSwap()
    {
        EffectsEngine effects;
        effects.prepareToPlay(48000.0, 512, 2);

        expect(effects.addEffect(
                   EffectsEngine::EffectType::Compressor, "Comp"),
               "Adding an effect must succeed");
        expect(effects.getNumberOfEffects() == 1,
               "Chain must hold one effect");

        // Signal passes through the chain.
        juce::AudioBuffer<float> buffer(2, 512);
        juce::MidiBuffer midi;
        fillSine(buffer, 440.0, 0.5f, 48000.0, 0);
        effects.processBlock(buffer, midi);
        expect(bufferPeak(buffer) > 0.05f,
               "Chain must pass signal");

        const auto id = effects.getEffects().front().id;

        // Bypass via the atomic flag takes the effect out.
        effects.setEffectBypassed(id, true);
        expect(effects.getEffects().front().bypassed,
               "Bypass flag must read back");
        effects.setEffectBypassed(id, false);

        // Swap storm: one thread processes continuously while
        // another adds / removes / clears. Must finish quickly,
        // with no crash and no deadlock (the audio thread takes
        // no lock at all now).
        std::atomic<bool> stop { false };
        std::atomic<long> blocksProcessed { 0 };

        std::thread audioThread([&]() {
            juce::AudioBuffer<float> block(2, 512);
            juce::MidiBuffer blockMidi;

            while (!stop.load())
            {
                fillSine(block, 440.0, 0.25f, 48000.0, 0);
                effects.processBlock(block, blockMidi);
                ++blocksProcessed;
            }
        });

        const auto startTime = std::chrono::steady_clock::now();

        std::thread editorThread([&]() {
            for (int i = 0; i < 300; ++i)
            {
                effects.addEffect(
                    EffectsEngine::EffectType::Equalizer, "EQ");
                effects.addEffect(
                    EffectsEngine::EffectType::Delay, "Dly");

                const auto current = effects.getEffects();

                for (const auto& info : current)
                    if (info.name == "EQ" || info.name == "Dly")
                        effects.removeEffect(info.id);

                if (i % 50 == 49)
                    effects.clearEffects();
            }
        });

        editorThread.join();
        stop.store(true);
        audioThread.join();

        const auto elapsedMs =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - startTime)
                .count();

        expect(blocksProcessed.load() > 100,
               "Audio thread must keep processing during chain edits");
        expect(elapsedMs < 10000,
               "Chain swap storm must complete in bounded time");

        effects.clearEffects();
        expect(effects.getNumberOfEffects() == 0,
               "Chain must be empty after clear");
    }

    //==========================================================================
    void testEqualizerLiveRetune()
    {
        EqualizerEngine eq;
        expect(eq.prepare(48000.0, 512, 2), "EQ must prepare");

        // Baseline: a 1 kHz sine through a flat EQ stays at its
        // own level.
        juce::AudioBuffer<float> buffer(2, 512);
        float flatPeak = 0.0f;

        for (int block = 0; block < 30; ++block)
        {
            fillSine(buffer, 1000.0, 0.25f, 48000.0, block * 512);
            eq.processBlock(buffer);
            flatPeak = juce::jmax(flatPeak, bufferPeak(buffer));
        }

        expect(near(flatPeak, 0.25f, 0.03f),
               "Flat EQ must pass the sine at its own level");

        // Retune WHILE processing runs on another thread: the
        // change must land (rebuilt on the audio thread) without
        // crashing or stalling either thread.
        std::atomic<bool> stop { false };

        std::thread audioThread([&]() {
            juce::AudioBuffer<float> block(2, 512);
            int offset = 0;

            while (!stop.load())
            {
                fillSine(block, 1000.0, 0.25f, 48000.0, offset);
                offset += 512;
                eq.processBlock(block);
            }
        });

        std::thread editorThread([&]() {
            for (int i = 0; i < 200; ++i)
            {
                eq.setBandGain(2, 18.0f);
                eq.setBandFrequency(2, 1000.0f);
                eq.setBandQ(2, 1.0f);
                eq.setLowCutFrequency(80.0f);
                eq.setHighCutFrequency(12000.0f);
                eq.setBandGain(2, 0.0f);
            }

            eq.setBandGain(2, 18.0f);
            eq.setBandFrequency(2, 1000.0f);
            eq.setBandQ(2, 1.0f);
        });

        editorThread.join();
        stop.store(true);
        audioThread.join();

        // Let the boosted band ring up, now from one thread.
        float boostedPeak = 0.0f;

        for (int block = 0; block < 60; ++block)
        {
            fillSine(buffer, 1000.0, 0.25f, 48000.0, block * 512);
            eq.processBlock(buffer);
            boostedPeak = juce::jmax(boostedPeak, bufferPeak(buffer));
        }

        expect(boostedPeak > flatPeak * 2.0f,
               "A +18 dB band change during processing must take effect");
    }

    //==========================================================================
    void testMidiPositionUnderContention()
    {
        MIDIPlaybackEngine engine;
        engine.prepare(48000.0, 512);
        engine.setTempo(120.0);

        // One real clip: four note on/off pairs on beats 0..3.
        juce::MidiMessageSequence sequence;

        for (int note = 0; note < 4; ++note)
        {
            auto noteOn = juce::MidiMessage::noteOn(
                1, 60 + note, (juce::uint8) 100);
            noteOn.setTimeStamp((double) note);
            sequence.addEvent(noteOn);

            auto noteOff = juce::MidiMessage::noteOff(
                1, 60 + note);
            noteOff.setTimeStamp(note + 0.5);
            sequence.addEvent(noteOff);
        }

        sequence.updateMatchedPairs();
        sequence.sort();

        expect(engine.addMIDIClip(sequence, 0.0, 4.0),
               "MIDI clip must be accepted");

        engine.startPlayback();

        // Contend the clip lock from another thread: adding a
        // very large clip holds the same ScopedLock (for the
        // sequence copy) that processBlock's TryLock contends
        // with. The large clips sit at beat 1000, far outside
        // the playback window, and the real clip is never
        // removed - so any missed gather is purely the lock.
        juce::MidiMessageSequence hugeSequence;

        for (int i = 0; i < 100000; ++i)
        {
            auto event = juce::MidiMessage::noteOn(
                1, 60, (juce::uint8) 1);
            event.setTimeStamp((i % 1000) * 0.001);
            hugeSequence.addEvent(event);
        }

        hugeSequence.sort();

        std::thread editorThread([&]() {
            for (int i = 0; i < 8; ++i)
                engine.addMIDIClip(hugeSequence, 1000.0, 1.0);
        });

        // 48000 Hz at 120 BPM: 24000 samples per beat, so a
        // 512-sample block advances 512/24000 beats. Run past
        // the end of the clip (5 beats), pacing the blocks so
        // the editor's lock holds overlap the run.
        const int blocks = 240;
        const double expectedBeats =
            blocks * 512.0 / 24000.0;

        int noteOns = 0;
        juce::MidiBuffer midi;

        auto countBlock = [&]() {
            midi.clear();
            engine.processBlock(midi, 512);

            for (const auto metadata : midi)
                if (metadata.getMessage().isNoteOn())
                    ++noteOns;
        };

        for (int block = 0; block < blocks; ++block)
        {
            countBlock();
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1));
        }

        editorThread.join();

        expect(std::abs(engine.getPositionInBeats()
                        - expectedBeats) < 1.0e-6,
               "MIDI position must advance by every block, "
               "contention or not");

        // Flush: with the lock free again, a few more blocks
        // must deliver any events the contended blocks deferred.
        // Every note-on arrives exactly once - deferred, never
        // dropped, never duplicated.
        for (int block = 0; block < 20; ++block)
            countBlock();

        expect(noteOns == 4,
               "All four note-ons must be delivered exactly once, "
               "deferred under contention but never dropped");

        engine.stopPlayback();
    }

    //==========================================================================
    // Core Integration: shared harness for the integrated engine
    // path. Runs one AudioEngine callback against the fake device
    // and returns the stereo peaks.
    struct IntegratedHarness
    {
        std::array<float, 512> in0 {}, in1 {}, out0 {}, out1 {};
        const float* inputs[2] = { in0.data(), in1.data() };
        float* outputs[2] = { out0.data(), out1.data() };
        juce::AudioIODeviceCallbackContext context {};

        void runBlock(AudioEngine& engine)
        {
            out0.fill(0.0f);
            out1.fill(0.0f);

            engine.audioDeviceIOCallbackWithContext(
                inputs, 2, outputs, 2, 512, context);
        }

        float peak() const
        {
            return juce::jmax(peakLeft(), peakRight());
        }

        float peakLeft() const
        {
            float peak = 0.0f;
            for (auto value : out0)
                peak = juce::jmax(peak, std::abs(value));
            return peak;
        }

        float peakRight() const
        {
            float peak = 0.0f;
            for (auto value : out1)
                peak = juce::jmax(peak, std::abs(value));
            return peak;
        }

        void fillInputSine(double& phase, double freq, float amp)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float value = amp * (float) std::sin(phase);
                in0[(size_t) i] = value;
                in1[(size_t) i] = value;
                phase += 2.0 * juce::MathConstants<double>::pi
                             * freq / 48000.0;
            }
        }
    };

    //==========================================================================
    // Core Integration (items 3, 5, 6, 8a): a simulated recording
    // through the engine callback lands on the timeline and plays
    // back non-silent through ProfessionalMixer -> graph, with
    // the channel's volume, mute, pan and solo all audible.
    void testCoreIntegrationRecording()
    {
        RecordingEngine recordingEngine;
        AdvancedRecordingManager recordingManager;
        CompingEngine compingEngine;
        TimelineClipArrangement arrangementView;
        AudioPlaybackEngine playback;

        expect(playback.initialize(48000.0, 512, 2),
               "CI: playback engine must initialise");

        ArrangementPlaybackBridge bridge(playback, arrangementView);

        RecordingArrangementIntegration integration(
            recordingEngine, recordingManager, compingEngine,
            arrangementView, bridge);

        ProfessionalMixer proMixer;
        TransportController transport;
        AudioEngine engine;

        engine.setRecordingEngine(&recordingEngine);
        engine.setPlaybackEngine(&playback);
        engine.setProfessionalMixer(&proMixer);
        engine.setTransportController(&transport);

        FakeAudioDevice device;
        engine.audioDeviceAboutToStart(&device);

        IntegratedHarness harness;

        // --- Record: fake device input (a 440 Hz sine) flows
        // through the engine callback into the recorder.
        const auto takeFile = juce::File::getSpecialLocation(
            juce::File::tempDirectory)
            .getChildFile("FusionCoreTake.wav");
        takeFile.deleteFile();

        expect(recordingEngine.startRecording(takeFile, 48000.0, 2),
               "CI: recording must start");
        engine.startRecording();

        double phase = 0.0;

        for (int block = 0; block < 8; ++block)
        {
            harness.fillInputSine(phase, 440.0, 0.5f);
            harness.runBlock(engine);
        }

        engine.stopRecording();
        recordingEngine.stopRecording();

        expect(takeFile.existsAsFile(),
               "CI: the take file must exist");

        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::AudioFormatReader> reader(
            wavFormat.createReaderFor(
                takeFile.createInputStream().release(), true));

        expect(reader != nullptr, "CI: the take must be readable");

        double takeDuration = 0.0;

        if (reader != nullptr)
        {
            takeDuration = (double) reader->lengthInSamples
                           / reader->sampleRate;
            reader.reset();
        }

        expect(takeDuration > 0.04,
               "CI: the take must hold the recorded audio");

        // --- The finished take lands on the timeline.
        const auto takeId = integration.recordTakeFinishedFromRecorder(
            "track-vox", 0.0, takeDuration);

        expect(takeId.isNotEmpty(),
               "CI: the take must be registered");
        expect(arrangementView.getNumLanes() == 1,
               "CI: one timeline lane must be created");
        expect(playback.getNumberOfClips() == 1,
               "CI: the bridge must load the take for playback");
        expect(playback.getTrackCount() == 1,
               "CI: the take must sit on track/channel 0");

        // --- Playback through the full integrated chain.
        engine.startPlayback();

        float unityPeak = 0.0f;

        for (int block = 0; block < 4; ++block)
        {
            harness.runBlock(engine);
            unityPeak = juce::jmax(unityPeak, harness.peak());
        }

        expect(unityPeak > 0.2f,
               "CI: the recorded take must render non-silent "
               "through mixer and graph");

        // The transport advanced by exactly the rendered blocks.
        expect(std::abs(transport.getPositionInSeconds()
                        - 4.0 * 512.0 / 48000.0) < 0.001,
               "CI: transport must advance by the rendered samples");

        // --- Item 6: volume.
        proMixer.setChannelVolume(0, 0.5f);
        transport.setPositionInSeconds(0.0);

        float halfPeak = 0.0f;

        for (int block = 0; block < 4; ++block)
        {
            harness.runBlock(engine);
            halfPeak = juce::jmax(halfPeak, harness.peak());
        }

        expect(halfPeak > 0.05f &&
               halfPeak < unityPeak * 0.75f,
               "CI: channel volume 0.5 must roughly halve the take");

        proMixer.setChannelVolume(0, 1.0f);

        // --- Item 6: mute silences the channel.
        proMixer.setChannelMuted(0, true);
        transport.setPositionInSeconds(0.0);
        harness.runBlock(engine);
        expect(near(harness.peak(), 0.0f),
               "CI: a muted channel must be silent");
        proMixer.setChannelMuted(0, false);

        // --- Item 6: pan hard left empties the right side.
        proMixer.setChannelPan(0, -1.0f);
        transport.setPositionInSeconds(0.0);
        harness.runBlock(engine);
        expect(harness.peakLeft() > 0.2f,
               "CI: hard-left pan must keep the left side sounding");
        expect(harness.peakRight() < harness.peakLeft() * 0.05f,
               "CI: hard-left pan must empty the right side");
        proMixer.setChannelPan(0, 0.0f);

        // --- Item 6: solo isolates the soloed channel.
        const auto otherFile = writeSineWav(
            "FusionCoreOther.wav", 1.0, 880.0, 0.25f);

        expect(playback.addAudioClip(otherFile, 0.0, 0.0, 1.0,
                                     1.0f, 1),
               "CI: second clip must load onto track 1");

        transport.setPositionInSeconds(0.0);

        float bothPeak = 0.0f;

        for (int block = 0; block < 20; ++block)
        {
            harness.runBlock(engine);
            bothPeak = juce::jmax(bothPeak, harness.peak());
        }

        expect(bothPeak > 0.6f,
               "CI: both tracks together must sum in the master");

        proMixer.setChannelSolo(0, true);
        transport.setPositionInSeconds(0.0);

        float soloPeak = 0.0f;

        for (int block = 0; block < 20; ++block)
        {
            harness.runBlock(engine);
            soloPeak = juce::jmax(soloPeak, harness.peak());
        }

        expect(soloPeak > 0.4f && soloPeak < 0.6f,
               "CI: solo must isolate track 0 (its 0.5 sine only)");

        proMixer.setChannelSolo(0, false);

        engine.stopPlayback();
        engine.audioDeviceStopped();

        takeFile.deleteFile();
        otherFile.deleteFile();
    }

    //==========================================================================
    // Core Integration (items 4, 8b, B, A): a MIDI clip sounds
    // through the synth and mixer exactly when the transport
    // reaches it, and automation evaluation reads the same
    // transport position the MIDI placement used.
    void testCoreIntegrationMidiTransport()
    {
        FusionSynth synth;
        MIDIInstrumentIntegration integration;
        integration.setBuiltinSynth(&synth);
        integration.setSamplerEnabled(false);
        integration.setDrumsEnabled(false);

        juce::MidiMessageSequence sequence;
        auto noteOn = juce::MidiMessage::noteOn(
            1, 60, (juce::uint8) 100);
        noteOn.setTimeStamp(1.0);
        auto noteOff = juce::MidiMessage::noteOff(1, 60);
        noteOff.setTimeStamp(1.5);
        sequence.addEvent(noteOn);
        sequence.addEvent(noteOff);
        sequence.sort();

        expect(integration.loadSequence(sequence, 0.0, 2.0),
               "CI: the MIDI clip must load");

        ProfessionalMixer proMixer;
        TransportController transport;
        transport.setTempo(120.0);

        AutomationEngine automationEngine;
        AutomationDriver driver;
        driver.setMixer(&proMixer);

        const auto laneId = automationEngine.createLane(
            "ch3", AutomationEngine::Parameter::Volume);
        automationEngine.addPoint(laneId, 0.0, 1.0f);
        automationEngine.addPoint(laneId, 1.0, 0.0f);

        expect(driver.bindLane(automationEngine, laneId, 3)
                   == AutomationDriver::BindResult::Bound,
               "CI: the volume lane must bind");

        AudioEngine engine;
        engine.setProfessionalMixer(&proMixer);
        engine.setMidiIntegration(&integration);
        engine.setMidiChannelIndex(1);
        engine.setTransportController(&transport);
        engine.setAutomationDriver(&driver);

        FakeAudioDevice device;
        engine.audioDeviceAboutToStart(&device);

        IntegratedHarness harness;

        engine.startPlayback();

        // At 120 BPM a 512-sample block spans ~0.0213 beats, so
        // the note at beat 1.0 first sounds in block 46.
        bool silentBeforeNote = true;
        float notePeak = 0.0f;

        for (int block = 0; block < 61; ++block)
        {
            harness.runBlock(engine);

            if (block < 46 && harness.peak() > 0.001f)
                silentBeforeNote = false;

            if (block >= 46)
                notePeak = juce::jmax(notePeak, harness.peak());
        }

        expect(silentBeforeNote,
               "CI: no MIDI sound before the transport reaches "
               "the note");
        expect(notePeak > 0.05f,
               "CI: the MIDI clip must sound through synth and "
               "mixer once the transport reaches it");

        // Item B: one clock. After 61 blocks the transport sits
        // at 61 blocks of samples, and the automation value the
        // driver last applied is the lane's value at (within one
        // block of) that same position.
        expect(std::abs(transport.getPositionInSeconds()
                        - 61.0 * 512.0 / 48000.0) < 0.001,
               "CI: transport position must equal the rendered "
               "sample count");

        const float laneNow = automationEngine.getValueAtTime(
            laneId, transport.getPositionInSeconds(), -1.0f);

        expect(std::abs(proMixer.getChannelVolume(3) - laneNow)
                   < 0.03f,
               "CI: automation must be evaluated from the same "
               "transport position that placed the MIDI note");

        engine.stopPlayback();
        engine.audioDeviceStopped();
    }

    //==========================================================================
    // Core Integration (items 5, 8c, A): a hosted-processor slot
    // in a channel's insert chain measurably changes the render,
    // and volume/pan automation lanes move the sounding channel.
    // Plugin-parameter lanes are refused honestly - no binding
    // target exists for them yet.
    void testCoreIntegrationInsertsAutomation()
    {
        const auto clipFile = writeSineWav(
            "FusionCoreInsert.wav", 2.0, 440.0, 0.5f);

        AudioPlaybackEngine playback;
        expect(playback.initialize(48000.0, 512, 2),
               "CI: playback engine must initialise");
        expect(playback.addAudioClip(clipFile, 0.0, 0.0, 2.0,
                                     1.0f, 0),
               "CI: clip must load onto track 0");

        ProfessionalMixer proMixer;
        TransportController transport;
        AutomationEngine automationEngine;
        AutomationDriver driver;
        driver.setMixer(&proMixer);

        AudioEngine engine;
        engine.setPlaybackEngine(&playback);
        engine.setProfessionalMixer(&proMixer);
        engine.setTransportController(&transport);
        engine.setAutomationDriver(&driver);

        FakeAudioDevice device;
        engine.audioDeviceAboutToStart(&device);

        IntegratedHarness harness;

        engine.startPlayback();

        auto renderPeakAtStart = [&]() {
            transport.setPositionInSeconds(0.0);
            float peak = 0.0f;

            for (int block = 0; block < 4; ++block)
            {
                harness.runBlock(engine);
                peak = juce::jmax(peak, harness.peak());
            }

            return peak;
        };

        const float dryPeak = renderPeakAtStart();
        expect(dryPeak > 0.3f, "CI: dry render must be non-silent");

        // --- Item 8c: a processor loaded through the channel's
        // plugin slot (the PluginHost mechanism) halves the gain.
        expect(proMixer.addChannelPlugin(
                   0, std::make_unique<GainProcessor>(0.5f), "Half"),
               "CI: a processor must load into the channel chain");
        expect(proMixer.getChannelEffectCount(0) == 1,
               "CI: the chain must hold the loaded processor");

        const float wetPeak = renderPeakAtStart();
        expect(wetPeak > 0.1f && wetPeak < dryPeak * 0.7f,
               "CI: the insert must measurably change the render");

        const auto effectId =
            proMixer.getChannelEffects(0).front().id;

        expect(proMixer.removeChannelEffect(0, effectId),
               "CI: the insert must be removable");
        expect(std::abs(renderPeakAtStart() - dryPeak) < 0.05f,
               "CI: removing the insert must restore the render");

        // --- Item A: a volume lane ramping 1.0 -> 0.0 over two
        // seconds audibly fades the channel out.
        const auto volumeLane = automationEngine.createLane(
            "ch0", AutomationEngine::Parameter::Volume);
        automationEngine.addPoint(volumeLane, 0.0, 1.0f);
        automationEngine.addPoint(volumeLane, 2.0, 0.0f);

        expect(driver.bindLane(automationEngine, volumeLane, 0)
                   == AutomationDriver::BindResult::Bound,
               "CI: the volume lane must bind");

        transport.setPositionInSeconds(0.0);

        float earlyPeak = 0.0f;
        float latePeak = 0.0f;

        for (int block = 0; block < 188; ++block)
        {
            harness.runBlock(engine);

            if (block < 4)
                earlyPeak = juce::jmax(earlyPeak, harness.peak());

            if (block >= 184)
                latePeak = juce::jmax(latePeak, harness.peak());
        }

        expect(earlyPeak > 0.3f,
               "CI: the ramp must start near full volume");
        expect(latePeak < earlyPeak * 0.25f,
               "CI: the volume lane must fade the render down");

        // --- Item A: a pan lane hard left empties the right side.
        driver.clearBindings();

        // The ramp left the channel volume near zero; with the
        // lane unbound, manual control resumes at unity.
        proMixer.setChannelVolume(0, 1.0f);

        const auto panLane = automationEngine.createLane(
            "ch0", AutomationEngine::Parameter::Pan);
        automationEngine.addPoint(panLane, 0.0, -1.0f);
        automationEngine.addPoint(panLane, 2.0, -1.0f);

        expect(driver.bindLane(automationEngine, panLane, 0)
                   == AutomationDriver::BindResult::Bound,
               "CI: the pan lane must bind");

        transport.setPositionInSeconds(0.0);
        harness.runBlock(engine);

        expect(harness.peakLeft() > 0.2f,
               "CI: the pan lane must keep the left side sounding");
        expect(harness.peakRight() < harness.peakLeft() * 0.05f,
               "CI: the pan lane must empty the right side");

        // --- Honest refusal: plugin-parameter lanes have no
        // binding target in EffectsEngine yet.
        const auto pluginLane = automationEngine.createLane(
            "ch0", AutomationEngine::Parameter::PluginParameter);

        expect(driver.bindLane(automationEngine, pluginLane, 0)
                   == AutomationDriver::BindResult::UnsupportedParameter,
               "CI: plugin-parameter lanes must be refused until "
               "a parameter binding exists");
        expect(driver.bindLane(automationEngine, "no-such-lane", 0)
                   == AutomationDriver::BindResult::LaneNotFound,
               "CI: a missing lane must be reported");

        engine.stopPlayback();
        engine.audioDeviceStopped();

        clipFile.deleteFile();
    }

    //==========================================================================
    // Core Integration (item 7, 8d): ProjectManager wired to the
    // live object graph - the timeline's clip manager and the
    // ProfessionalMixer's own MixerEngine - round-trips.
    void testCoreIntegrationProject()
    {
        const auto wavFile = writeSineWav(
            "FusionCoreProject.wav", 1.0, 440.0, 0.5f);

        TrackManager trackManager;
        TimelineClipArrangement arrangementView;
        ProfessionalMixer proMixer;
        Arrangement arrangement;
        PluginHost pluginHost;

        ProjectManager project(
            trackManager,
            arrangementView.getClipManager(),
            proMixer.getMixerEngine(),
            arrangement,
            pluginHost);

        auto& track = trackManager.addTrack(TrackType::Audio, "Vox");
        track.volume = 0.8f;
        track.pan = -0.25f;
        const auto trackId = track.id;

        proMixer.setChannelVolume(0, 0.66f);
        proMixer.setChannelPan(0, -0.4f);
        proMixer.setMasterVolume(1.1f);

        auto* clip =
            arrangementView.getClipManager().addAudioClip("Vox Take");
        expect(clip != nullptr, "CI: clip must be created");
        expect(clip->loadAudioFile(wavFile),
               "CI: clip must load the WAV");
        clip->setStartTime(1.5);
        clip->setDuration(1.0);

        juce::TemporaryFile projectFile(".fusionproj");

        expect(project.saveProject(projectFile.getFile()),
               "CI: project save must succeed");

        trackManager.clearTracks();
        arrangementView.getClipManager().removeAllClips();
        proMixer.setChannelVolume(0, 0.1f);
        proMixer.setMasterVolume(0.5f);

        expect(project.loadProject(projectFile.getFile()),
               "CI: project load must succeed");

        expect(trackManager.getNumTracks() == 1,
               "CI: the track must round-trip");

        if (trackManager.getNumTracks() == 1)
        {
            const auto* loaded = trackManager.getTrackAt(0);
            expect(loaded->id == trackId,
                   "CI: track id must round-trip");
            expect(near(loaded->volume, 0.8f),
                   "CI: track volume must round-trip");
        }

        expect(arrangementView.getClipManager().getNumClips() == 1,
               "CI: the timeline clip must round-trip");
        expect(near(proMixer.getChannelVolume(0), 0.66f),
               "CI: the live mixer channel must round-trip");
        expect(near(proMixer.getMasterVolume(), 1.1f),
               "CI: the live master volume must round-trip");

        // Recovery through the same wiring.
        juce::TemporaryFile recoveryFile(".fusionproj");
        project.setRecoveryFile(recoveryFile.getFile());
        project.deleteRecovery();
        expect(project.autosave(), "CI: autosave must succeed");
        expect(project.hasRecovery(),
               "CI: recovery must exist after autosave");
        project.deleteRecovery();

        wavFile.deleteFile();
    }

    //==========================================================================
    // Core Integration (item 8e): a recorded take exported
    // through MasteringExportEngine produces a valid, non-silent
    // WAV.
    void testCoreIntegrationExport()
    {
        RecordingEngine recordingEngine;

        const auto takeFile = juce::File::getSpecialLocation(
            juce::File::tempDirectory)
            .getChildFile("FusionCoreExportTake.wav");
        takeFile.deleteFile();

        expect(recordingEngine.startRecording(takeFile, 48000.0, 2),
               "CI: export take recording must start");

        juce::AudioBuffer<float> block(2, 512);

        for (int b = 0; b < 94; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float value = 0.5f * (float) std::sin(
                    2.0 * juce::MathConstants<double>::pi * 440.0
                    * (b * 512 + i) / 48000.0);

                block.setSample(0, i, value);
                block.setSample(1, i, value);
            }

            recordingEngine.processAudio(block, 512);
        }

        recordingEngine.stopRecording();

        expect(takeFile.existsAsFile(),
               "CI: the export take must exist");

        Arrangement arrangement;
        arrangement.setTempo(120.0);

        const auto regionId = arrangement.addAudioRegion(
            juce::Uuid(), "Take", takeFile, 0.0, 2.0);

        expect(regionId != juce::Uuid::null(),
               "CI: the take region must be added");

        MasteringExportEngine exporter;

        juce::TemporaryFile mixFile(".wav");
        mixFile.getFile().deleteFile();

        expect(exporter.exportMix(
                   arrangement, mixFile.getFile(), 48000.0, 24),
               "CI: the mix export must succeed");

        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::AudioFormatReader> reader(
            wavFormat.createReaderFor(
                mixFile.getFile().createInputStream().release(),
                true));

        expect(reader != nullptr, "CI: the export must be readable");

        if (reader != nullptr)
        {
            juce::AudioBuffer<float> content(
                2, (int) reader->lengthInSamples);
            reader->read(&content, 0,
                         (int) reader->lengthInSamples,
                         0, true, true);
            expect(bufferPeak(content) > 0.3f,
                   "CI: the exported mix must contain the take");
            reader.reset();
        }

        takeFile.deleteFile();
    }

    //==========================================================================
    // Completion Item 2 (MultitrackRecorder): two armed tracks
    // on different input paths record simultaneously through the
    // real AudioEngine callback - two files, each carrying only
    // its own channel's signal, equal lengths - and both takes
    // land on their own timeline lanes and play back. A single
    // armed track records through the same path.
    void testMultitrackRecorder()
    {
        // I/O Setup: two mono input paths on device channels 0
        // and 2; every default path deactivated.
        IOConfiguration config;

        for (int i = 0; i < config.getNumInputs(); ++i)
            config.setInputActive(i, false);

        IOConfiguration::Path pathA;
        pathA.name = "In A";
        pathA.format = IOConfiguration::PathFormat::Mono;
        pathA.deviceChannel = 0;
        pathA.active = true;

        IOConfiguration::Path pathB;
        pathB.name = "In B";
        pathB.format = IOConfiguration::PathFormat::Mono;
        pathB.deviceChannel = 2;
        pathB.active = true;

        expect(config.addInput(pathA), "MT: path A must be accepted");
        expect(config.addInput(pathB), "MT: path B must be accepted");

        struct Harness4
        {
            std::array<float, 512> in0 {}, in1 {}, in2 {}, in3 {};
            std::array<float, 512> out0 {}, out1 {}, out2 {}, out3 {};
            const float* inputs[4] = {
                in0.data(), in1.data(), in2.data(), in3.data() };
            float* outputs[4] = {
                out0.data(), out1.data(), out2.data(), out3.data() };
            juce::AudioIODeviceCallbackContext context {};

            void runBlock(AudioEngine& engine)
            {
                engine.audioDeviceIOCallbackWithContext(
                    inputs, 4, outputs, 4, 512, context);
            }

            void fillSine(std::array<float, 512>& channel,
                          double& phase, double freq, float amp)
            {
                for (int i = 0; i < 512; ++i)
                {
                    channel[(size_t) i] =
                        amp * (float) std::sin(phase);
                    phase += 2.0 * juce::MathConstants<double>::pi
                                 * freq / 48000.0;
                }
            }
        };

        auto readMonoFile = [](const juce::File& file,
                               juce::AudioBuffer<float>& content,
                               int& channelCount) {
            juce::WavAudioFormat wavFormat;
            std::unique_ptr<juce::AudioFormatReader> reader(
                wavFormat.createReaderFor(
                    file.createInputStream().release(), true));

            if (reader == nullptr)
                return 0;

            channelCount = (int) reader->numChannels;
            const int length = (int) reader->lengthInSamples;

            content.setSize(1, length);
            reader->read(&content, 0, length, 0, true, false);
            return length;
        };

        auto countCrossings = [](const juce::AudioBuffer<float>& b) {
            int crossings = 0;

            for (int i = 1; i < b.getNumSamples(); ++i)
            {
                const float prev = b.getSample(0, i - 1);
                const float curr = b.getSample(0, i);

                if ((prev <= 0.0f && curr > 0.0f) ||
                    (prev >= 0.0f && curr < 0.0f))
                    ++crossings;
            }

            return crossings;
        };

        const auto tempDir =
            juce::File::getSpecialLocation(juce::File::tempDirectory);

        const auto fileA = tempDir.getChildFile("FusionMT_A.wav");
        const auto fileB = tempDir.getChildFile("FusionMT_B.wav");
        fileA.deleteFile();
        fileB.deleteFile();

        MultitrackRecorder recorder;
        AudioEngine engine;
        engine.setMultitrackRecorder(&recorder);
        engine.setIOConfiguration(config);

        FakeAudioDevice4 device;
        engine.audioDeviceAboutToStart(&device);

        std::vector<MultitrackRecorder::TrackRequest> requests;
        requests.push_back({ "track-a", "In A", fileA });
        requests.push_back({ "track-b", "In B", fileB });

        expect(recorder.startRecording(requests, config, 48000.0, 512),
               "MT: multitrack recording must start");
        expect(recorder.isRecording(),
               "MT: recorder must report recording");

        engine.startRecording();

        Harness4 harness;
        double phaseA = 0.0, phaseDecoy = 0.0, phaseB = 0.0;

        for (int block = 0; block < 16; ++block)
        {
            harness.fillSine(harness.in0, phaseA, 220.0, 0.4f);
            harness.fillSine(harness.in1, phaseDecoy, 440.0, 0.9f);
            harness.fillSine(harness.in2, phaseB, 880.0, 0.3f);
            harness.in3.fill(0.0f);
            harness.runBlock(engine);
        }

        engine.stopRecording();
        recorder.stopRecording();
        engine.audioDeviceStopped();

        expect(!recorder.hasWriteError(),
               "MT: no write error may be reported");

        const auto takes = recorder.getCompletedTakes();
        expect(takes.size() == 2, "MT: two takes must complete");
        expect(takes.size() == 2 &&
               takes[0].samplesRecorded == 16 * 512 &&
               takes[1].samplesRecorded == 16 * 512,
               "MT: both takes must receive identical sample counts");

        juce::AudioBuffer<float> contentA, contentB;
        int channelsA = 0, channelsB = 0;

        const int lengthA = readMonoFile(fileA, contentA, channelsA);
        const int lengthB = readMonoFile(fileB, contentB, channelsB);

        expect(channelsA == 1 && channelsB == 1,
               "MT: each take must hold only its path's one channel");
        expect(lengthA == lengthB && lengthA >= 8000,
               "MT: both takes must have equal lengths");

        expect(bufferPeak(contentA) > 0.3f &&
               bufferPeak(contentA) < 0.5f,
               "MT: take A must carry channel 0's 0.4 sine only "
               "(not the 0.9 decoy on channel 1)");
        expect(bufferPeak(contentB) > 0.2f &&
               bufferPeak(contentB) < 0.4f,
               "MT: take B must carry channel 2's 0.3 sine only");

        const int crossingsA = countCrossings(contentA);
        const int crossingsB = countCrossings(contentB);

        expect(crossingsA >= 60 && crossingsA <= 90,
               "MT: take A must be the 220 Hz signal");
        expect(crossingsB >= 260 && crossingsB <= 340,
               "MT: take B must be the 880 Hz signal");

        // --- Both takes land on their own lanes and play back.
        RecordingEngine dummyRecorder;
        AdvancedRecordingManager recordingManager;
        CompingEngine compingEngine;
        TimelineClipArrangement arrangementView;
        AudioPlaybackEngine playback;

        expect(playback.initialize(48000.0, 512, 2),
               "MT: playback engine must initialise");

        ArrangementPlaybackBridge bridge(playback, arrangementView);

        RecordingArrangementIntegration integration(
            dummyRecorder, recordingManager, compingEngine,
            arrangementView, bridge);

        const double durationA = lengthA / 48000.0;
        const double durationB = lengthB / 48000.0;

        expect(integration.recordTakeFinished(
                   fileA, "track-a", 0.0, durationA).isNotEmpty(),
               "MT: take A must be placed");
        expect(integration.recordTakeFinished(
                   fileB, "track-b", 0.0, durationB).isNotEmpty(),
               "MT: take B must be placed");
        expect(arrangementView.getNumLanes() == 2,
               "MT: each take must land on its own lane");
        expect(playback.getTrackCount() == 2,
               "MT: the bridge must load both takes on separate "
               "tracks");

        ProfessionalMixer proMixer;
        TransportController transport;
        AudioEngine playEngine;
        playEngine.setPlaybackEngine(&playback);
        playEngine.setProfessionalMixer(&proMixer);
        playEngine.setTransportController(&transport);

        FakeAudioDevice stereoDevice;
        playEngine.audioDeviceAboutToStart(&stereoDevice);

        IntegratedHarness playHarness;
        playEngine.startPlayback();

        float playPeak = 0.0f;

        for (int block = 0; block < 6; ++block)
        {
            playHarness.runBlock(playEngine);
            playPeak = juce::jmax(playPeak, playHarness.peak());
        }

        expect(playPeak > 0.2f,
               "MT: both multitrack takes must render non-silent "
               "through the integrated path");

        playEngine.stopPlayback();
        playEngine.audioDeviceStopped();

        // --- One armed track through the same path.
        const auto fileC = tempDir.getChildFile("FusionMT_C.wav");
        fileC.deleteFile();

        MultitrackRecorder singleRecorder;
        AudioEngine singleEngine;
        singleEngine.setMultitrackRecorder(&singleRecorder);
        singleEngine.setIOConfiguration(config);

        FakeAudioDevice4 device2;
        singleEngine.audioDeviceAboutToStart(&device2);

        std::vector<MultitrackRecorder::TrackRequest> singleRequest;
        singleRequest.push_back({ "track-b", "In B", fileC });

        expect(singleRecorder.startRecording(
                   singleRequest, config, 48000.0, 512),
               "MT: a single armed track must record");

        singleEngine.startRecording();

        Harness4 harness2;
        double phaseC = 0.0;

        for (int block = 0; block < 8; ++block)
        {
            harness2.in0.fill(0.0f);
            harness2.in1.fill(0.0f);
            harness2.fillSine(harness2.in2, phaseC, 880.0, 0.3f);
            harness2.in3.fill(0.0f);
            harness2.runBlock(singleEngine);
        }

        singleEngine.stopRecording();
        singleRecorder.stopRecording();
        singleEngine.audioDeviceStopped();

        juce::AudioBuffer<float> contentC;
        int channelsC = 0;
        const int lengthC = readMonoFile(fileC, contentC, channelsC);

        expect(channelsC == 1 && lengthC >= 4000,
               "MT: the single take must hold its channel");
        expect(bufferPeak(contentC) > 0.2f &&
               bufferPeak(contentC) < 0.4f,
               "MT: the single take must carry channel 2's signal");

        const int crossingsC = countCrossings(contentC);
        expect(crossingsC >= 120 && crossingsC <= 180,
               "MT: the single take must be the 880 Hz signal");

        fileA.deleteFile();
        fileB.deleteFile();
        fileC.deleteFile();
    }

    //==========================================================================
    // Completion Item 3 (PluginSessionRestorer): a project
    // saved with built-in processors in a channel chain loads
    // with the chain rebuilt - same types, same bypass flags,
    // same render - and a project naming a plugin that does
    // not exist loads clean with the miss reported, not fatal.
    // A project file saved without the restorer (the old
    // format) still loads unchanged.
    void testPluginSessionRestorer()
    {
        TrackManager trackManager;
        TimelineClipArrangement arrangementView;
        ProfessionalMixer proMixer;
        Arrangement arrangement;
        PluginHost pluginHost;

        expect(proMixer.prepare(48000.0, 512, 2),
               "PSR: the mixer must prepare");

        PluginSessionRestorer restorer(pluginHost, proMixer);
        restorer.setAudioConfiguration(48000.0, 512);

        ProjectManager project(
            trackManager,
            arrangementView.getClipManager(),
            proMixer.getMixerEngine(),
            arrangement,
            pluginHost);

        project.setPluginRestorer(&restorer);

        expect(proMixer.addChannelEffect(
                   0, EffectsEngine::EffectType::Compressor, "Comp"),
               "PSR: the compressor must load");
        expect(proMixer.addChannelEffect(
                   0, EffectsEngine::EffectType::Equalizer, "EQ"),
               "PSR: the equalizer must load");

        const auto eqId = proMixer.getChannelEffects(0).back().id;
        proMixer.setChannelEffectBypassed(0, eqId, true);

        auto renderChannelPeak = [&]() {
            juce::AudioBuffer<float> in(2, 512);
            fillSine(in, 1000.0, 0.5f, 48000.0, 0);
            juce::AudioBuffer<float> out(2, 512);

            proMixer.beginBlock(512);
            proMixer.processChannel(0, in, 512);
            proMixer.finishBlock(out, 512);

            return bufferPeak(out);
        };

        // Two renders: the first settles the compressor's
        // envelope, the second is the measured reference. The
        // post-load chain is freshly built, so it must replay
        // the same pair.
        const float refPeak1 = renderChannelPeak();
        const float refPeak2 = renderChannelPeak();

        expect(refPeak2 > 0.1f,
               "PSR: the reference render must be non-silent");

        juce::TemporaryFile projectFile(".fusionproj");

        expect(project.saveProject(projectFile.getFile()),
               "PSR: project save must succeed");

        proMixer.clearChannelEffects(0);
        expect(proMixer.getChannelEffectCount(0) == 0,
               "PSR: the chain must scramble to empty");

        expect(project.loadProject(projectFile.getFile()),
               "PSR: project load must succeed");
        expect(project.hasPluginLoadReport(),
               "PSR: the load must produce a plugin report");

        const auto& report = project.getLastPluginLoadReport();
        expect(report.restoredCount == 2,
               "PSR: both built-ins must be restored");
        expect(!report.hasMisses(),
               "PSR: no plugin may be missed");

        const auto restored = proMixer.getChannelEffects(0);
        expect(restored.size() == 2,
               "PSR: the chain must hold both effects again");
        expect(restored.size() == 2 &&
               restored[0].type ==
                   EffectsEngine::EffectType::Compressor &&
               restored[1].type ==
                   EffectsEngine::EffectType::Equalizer,
               "PSR: the chain order and types must be restored");
        expect(restored.size() == 2 && restored[1].bypassed,
               "PSR: the bypass flag must be restored");

        const float loadPeak1 = renderChannelPeak();
        const float loadPeak2 = renderChannelPeak();

        expect(std::abs(loadPeak1 - refPeak1) < 0.02f &&
               std::abs(loadPeak2 - refPeak2) < 0.02f,
               "PSR: the restored chain must render like the "
               "saved one");

        proMixer.clearChannelEffects(0);

        const float dryPeak = renderChannelPeak();
        expect(std::abs(dryPeak - refPeak2) > 0.02f,
               "PSR: the restored chain must differ from dry, "
               "so the render match above is meaningful");

        // --- Missing plugin: reported, never fatal.
        juce::ValueTree missingRoot(PluginSessionRestorer::nodeType());

        juce::ValueTree channelNode("Channel");
        channelNode.setProperty("index", 3, nullptr);

        juce::ValueTree slot("Slot");
        slot.setProperty("kind", "plugin", nullptr);
        slot.setProperty("name", "No Such Plugin", nullptr);
        slot.setProperty("manufacturer", "Nobody", nullptr);
        slot.setProperty("format", "VST3", nullptr);
        slot.setProperty(
            "identifier",
            "C:\\nonexistent\\NoSuchPlugin.vst3",
            nullptr);
        slot.setProperty("identified", true, nullptr);
        slot.setProperty("enabled", true, nullptr);
        slot.setProperty("bypassed", false, nullptr);

        channelNode.appendChild(slot, nullptr);
        missingRoot.appendChild(channelNode, nullptr);

        // Rebuild channel 0 first so the wholesale clear the
        // restore performs is observable.
        expect(proMixer.addChannelEffect(
                   0, EffectsEngine::EffectType::Compressor, "Comp"),
               "PSR: the chain must rebuild for the clear check");

        const auto missReport =
            restorer.restoreChannelPlugins(missingRoot);

        expect(missReport.restoredCount == 0,
               "PSR: the missing plugin must not be restored");
        expect(missReport.missed.size() == 1,
               "PSR: exactly one miss must be reported");
        expect(missReport.missed.size() == 1 &&
               missReport.missed[0].channel == 3 &&
               missReport.missed[0].name == "No Such Plugin",
               "PSR: the miss must name the plugin and channel");
        expect(missReport.summary().contains("No Such Plugin"),
               "PSR: the report summary must surface the miss");
        expect(proMixer.getChannelEffectCount(3) == 0,
               "PSR: the missed slot must stay empty");
        expect(proMixer.getChannelEffectCount(0) == 0,
               "PSR: a load replaces every chain wholesale");

        // --- Old format: a project saved with no restorer bound
        // loads through a restorer-bound manager unchanged.
        TrackManager oldTracks;
        TimelineClipArrangement oldView;
        ProfessionalMixer oldMixer;
        Arrangement oldArrangement;
        PluginHost oldHost;

        ProjectManager oldProject(
            oldTracks,
            oldView.getClipManager(),
            oldMixer.getMixerEngine(),
            oldArrangement,
            oldHost);

        juce::TemporaryFile oldFile(".fusionproj");

        expect(oldProject.saveProject(oldFile.getFile()),
               "PSR: the old-format save must succeed");
        expect(project.loadProject(oldFile.getFile()),
               "PSR: the old-format project must still load");
        expect(!project.hasPluginLoadReport(),
               "PSR: a file without the section produces no "
               "plugin report");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    testAudioGraph();
    testProfessionalMixer();
    testMidiRouting();
    testProjectManager();
    testMasteringExport();
    testSampler();
    testRecordingArrangement();
    testBuiltinSynth();
    testBuiltinSounds();
    testModulation();
    testGate();
    testSaturation();
    testLimiter();
    testMetering();
    testEffectsRack();
    testIOConfiguration();
    testIOPathResolverConsumption();
    testGraphProcessorContract();
    testEngineGraphPath();
    testEffectsChainSwap();
    testEqualizerLiveRetune();
    testMidiPositionUnderContention();
    testCoreIntegrationRecording();
    testCoreIntegrationMidiTransport();
    testCoreIntegrationInsertsAutomation();
    testCoreIntegrationProject();
    testCoreIntegrationExport();
    testMultitrackRecorder();
    testPluginSessionRestorer();

    if (failures == 0)
        std::cout << "All integration tests passed\n";

    return failures == 0 ? 0 : 1;
}
