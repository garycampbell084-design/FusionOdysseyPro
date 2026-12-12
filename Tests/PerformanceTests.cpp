//==============================================================================
// FusionDAW - Performance and stability tests (Step 53:
// AudioPerformanceTests; Audio Engine pass items 2 and 3)
//
// Headless tests that drive the real integrated AudioEngine
// callback (playback -> ProfessionalMixer -> FusionAudioGraph)
// through a fake device, following the expect() pattern of the
// other suites:
//
//   1. Performance budget: a representative session (16 audio
//      tracks with clips, an EQ + compressor insert chain on
//      every mixer channel, sends, the MIDI instrument
//      integration sounding on its own channel, and an automation
//      lane bound) is rendered for a sustained run of blocks at
//      48 kHz / 512 samples. Every block's processing time is
//      measured against the block's real-time budget (the block
//      period, 10.667 ms); blocks over budget are counted as
//      dropouts and the actual numbers are printed.
//
//   2. Long-session stability: ten minutes of audio (56,250
//      blocks) rendered through the same integrated path. The
//      output must stay non-silent in every window, stay bounded
//      (no runaway levels), contain no NaN or Inf sample, and the
//      transport must end at exactly the rendered sample count.
//
// No audio device is used.
//==============================================================================

#include "AudioEngine.h"
#include "AudioPlaybackEngine.h"
#include "ProfessionalMixer.h"
#include "MIDIInstrumentIntegration.h"
#include "FusionSynth.h"
#include "TransportController.h"
#include "AutomationDriver.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>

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

        if (stream != nullptr)
        {
            std::unique_ptr<juce::AudioFormatWriter> writer(
                format.createWriterFor(
                    stream.release(), sampleRate, 2, 16, {}, 0));

            if (writer != nullptr)
                writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
        }

        return file;
    }

    //==========================================================================
    // The smallest stereo fake device, mirroring IntegrationTests.
    class FakeAudioDevice : public juce::AudioIODevice
    {
    public:
        FakeAudioDevice()
            : juce::AudioIODevice("Performance Fake Device", "Fake")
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

    struct StereoHarness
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
            float result = 0.0f;

            for (auto value : out0)
                result = juce::jmax(result, std::abs(value));

            for (auto value : out1)
                result = juce::jmax(result, std::abs(value));

            return result;
        }
    };

    //==========================================================================
    // Item 2: per-block processing time vs the real-time budget.
    void testPerformanceBudget()
    {
        constexpr int trackCount = 16;
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr double budgetMs =
            blockSize / sampleRate * 1000.0;   // 10.667 ms

        AudioPlaybackEngine playback;
        expect(playback.initialize(sampleRate, blockSize, 2),
               "PERF: playback engine must initialise");

        std::vector<juce::File> clipFiles;

        for (int track = 0; track < trackCount; ++track)
        {
            const auto file = writeSineWav(
                "FusionPerfTrack" + juce::String(track) + ".wav",
                2.0, 110.0 + 55.0 * track, 0.15f);

            clipFiles.push_back(file);

            expect(playback.addAudioClip(
                       file, 0.0, 0.0, 2.0, 1.0f, track),
                   "PERF: every track clip must load");
        }

        expect(playback.getTrackCount() == trackCount,
               "PERF: the session must hold 16 tracks");

        // MIDI instruments on their own mixer channel.
        FusionSynth synth;
        MIDIInstrumentIntegration midiIntegration;
        midiIntegration.setBuiltinSynth(&synth);
        midiIntegration.setSamplerEnabled(false);
        midiIntegration.setDrumsEnabled(false);

        juce::MidiMessageSequence sequence;

        for (int beat = 0; beat < 4; ++beat)
        {
            const int pitch = 60 + (beat % 4) * 3;

            auto noteOn = juce::MidiMessage::noteOn(
                1, pitch, (juce::uint8) 100);
            noteOn.setTimeStamp((double) beat);
            auto noteOff = juce::MidiMessage::noteOff(1, pitch);
            noteOff.setTimeStamp(beat + 0.9);

            sequence.addEvent(noteOn);
            sequence.addEvent(noteOff);
        }

        sequence.sort();

        expect(midiIntegration.loadSequence(sequence, 0.0, 4.0),
               "PERF: the MIDI clip must load");

        ProfessionalMixer proMixer;
        TransportController transport;
        transport.setTempo(120.0);
        transport.setLoopEnabled(true);
        transport.setLoopRange(0.0, 2.0);
        transport.setProjectLength(120.0);

        // Automation: a volume lane riding channel 0.
        AutomationEngine automationEngine;
        AutomationDriver automationDriver;
        automationDriver.setMixer(&proMixer);

        const auto laneId = automationEngine.createLane(
            "ch0", AutomationEngine::Parameter::Volume);
        automationEngine.addPoint(laneId, 0.0, 1.0f);
        automationEngine.addPoint(laneId, 1.0, 0.4f);
        automationEngine.addPoint(laneId, 2.0, 1.0f);

        expect(automationDriver.bindLane(automationEngine, laneId, 0)
                   == AutomationDriver::BindResult::Bound,
               "PERF: the automation lane must bind");

        AudioEngine engine;
        engine.setPlaybackEngine(&playback);
        engine.setProfessionalMixer(&proMixer);
        engine.setMidiIntegration(&midiIntegration);
        engine.setMidiChannelIndex(trackCount);
        engine.setTransportController(&transport);
        engine.setAutomationDriver(&automationDriver);

        FakeAudioDevice device;
        engine.audioDeviceAboutToStart(&device);

        // Insert chains on every channel (EQ + compressor), a
        // reverb on the first channel, sends feeding bus 1.
        for (int channel = 0; channel < trackCount; ++channel)
        {
            expect(proMixer.addChannelEffect(
                       channel, EffectsEngine::EffectType::Equalizer,
                       "EQ"),
                   "PERF: channel EQ must load");
            expect(proMixer.addChannelEffect(
                       channel, EffectsEngine::EffectType::Compressor,
                       "Comp"),
                   "PERF: channel compressor must load");
            proMixer.setSendLevel(channel, 0, 0.25f);
        }

        expect(proMixer.addChannelEffect(
                   0, EffectsEngine::EffectType::Reverb, "Verb"),
               "PERF: channel reverb must load");

        StereoHarness harness;
        engine.startPlayback();

        // Warm-up: lazy state (synth voices, effect state,
        // snapshot publication) settles before measuring.
        float warmPeak = 0.0f;

        for (int block = 0; block < 100; ++block)
        {
            harness.runBlock(engine);
            warmPeak = juce::jmax(warmPeak, harness.peak());
        }

        expect(warmPeak > 0.05f,
               "PERF: the measured session must actually sound "
               "(the numbers must not be an idle path)");

        constexpr int measuredBlocks = 1000;
        std::vector<double> durations;
        durations.reserve(measuredBlocks);

        int dropouts = 0;
        double maxMs = 0.0;
        double totalMs = 0.0;

        for (int block = 0; block < measuredBlocks; ++block)
        {
            const auto start = std::chrono::steady_clock::now();
            harness.runBlock(engine);
            const auto elapsed =
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - start)
                    .count();

            durations.push_back(elapsed);
            totalMs += elapsed;
            maxMs = juce::jmax(maxMs, elapsed);

            if (elapsed > budgetMs)
                ++dropouts;
        }

        engine.stopPlayback();
        engine.audioDeviceStopped();

        std::vector<double> sorted = durations;
        std::sort(sorted.begin(), sorted.end());

        const double meanMs = totalMs / measuredBlocks;
        const double p95Ms = sorted[(size_t) (measuredBlocks * 0.95)];

        std::cout << "PERF: blocks=" << measuredBlocks
                  << " mean=" << meanMs << " ms"
                  << " p95=" << p95Ms << " ms"
                  << " max=" << maxMs << " ms"
                  << " budget=" << budgetMs << " ms"
                  << " dropouts=" << dropouts << '\n';

        expect(dropouts == 0,
               "PERF: no block may exceed the real-time budget "
               "(dropout count must be zero)");
        expect(maxMs < budgetMs,
               "PERF: the slowest block must fit the budget");
        expect(meanMs < budgetMs * 0.5,
               "PERF: the mean block must sit well inside the "
               "budget");

        for (const auto& file : clipFiles)
            file.deleteFile();
    }

    //==========================================================================
    // Item 3: ten minutes through the integrated path.
    void testLongSessionStability()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int totalBlocks = 56250;   // exactly 600 s

        AudioPlaybackEngine playback;
        expect(playback.initialize(sampleRate, blockSize, 2),
               "LONG: playback engine must initialise");

        // Two audio tracks sounding for the first minute (tiled
        // 4-second clips); the synth carries the rest.
        const auto trackFileA = writeSineWav(
            "FusionLongA.wav", 4.0, 440.0, 0.3f);
        const auto trackFileB = writeSineWav(
            "FusionLongB.wav", 4.0, 554.0, 0.3f);

        for (int tile = 0; tile < 15; ++tile)
        {
            const double start = tile * 4.0;

            expect(playback.addAudioClip(
                       trackFileA, start, 0.0, 4.0, 1.0f, 0),
                   "LONG: track A tiles must load");
            expect(playback.addAudioClip(
                       trackFileB, start, 0.0, 4.0, 1.0f, 1),
                   "LONG: track B tiles must load");
        }

        // A synth note every 2 s for the full ten minutes
        // (120 BPM: a note every 4 beats, 3 beats long).
        FusionSynth synth;
        MIDIInstrumentIntegration midiIntegration;
        midiIntegration.setBuiltinSynth(&synth);
        midiIntegration.setSamplerEnabled(false);
        midiIntegration.setDrumsEnabled(false);

        juce::MidiMessageSequence sequence;
        const int pitches[4] = { 60, 64, 67, 72 };

        for (int beat = 0, note = 0; beat < 1200; beat += 4, ++note)
        {
            const int pitch = pitches[note % 4];

            auto noteOn = juce::MidiMessage::noteOn(
                1, pitch, (juce::uint8) 100);
            noteOn.setTimeStamp((double) beat);
            auto noteOff = juce::MidiMessage::noteOff(1, pitch);
            noteOff.setTimeStamp(beat + 3.0);

            sequence.addEvent(noteOn);
            sequence.addEvent(noteOff);
        }

        sequence.sort();

        expect(midiIntegration.loadSequence(sequence, 0.0, 1200.0),
               "LONG: the ten-minute MIDI clip must load");

        ProfessionalMixer proMixer;
        TransportController transport;
        transport.setTempo(120.0);
        transport.setProjectLength(900.0);

        AudioEngine engine;
        engine.setPlaybackEngine(&playback);
        engine.setProfessionalMixer(&proMixer);
        engine.setMidiIntegration(&midiIntegration);
        engine.setMidiChannelIndex(2);
        engine.setTransportController(&transport);

        FakeAudioDevice device;
        engine.audioDeviceAboutToStart(&device);

        StereoHarness harness;
        engine.startPlayback();

        const auto wallStart = std::chrono::steady_clock::now();

        float globalPeak = 0.0f;
        float windowPeak = 0.0f;
        float firstWindowPeak = 0.0f;
        float lastWindowPeak = 0.0f;
        long nonFiniteSamples = 0;
        int silentWindows = 0;

        constexpr int windowBlocks = 1000;

        for (int block = 0; block < totalBlocks; ++block)
        {
            harness.runBlock(engine);

            for (auto value : harness.out0)
            {
                if (! std::isfinite(value))
                    ++nonFiniteSamples;

                windowPeak = juce::jmax(windowPeak, std::abs(value));
            }

            for (auto value : harness.out1)
            {
                if (! std::isfinite(value))
                    ++nonFiniteSamples;

                windowPeak = juce::jmax(windowPeak, std::abs(value));
            }

            if ((block + 1) % windowBlocks == 0 || block + 1 == totalBlocks)
            {
                if (windowPeak <= 0.01f)
                    ++silentWindows;

                if (block + 1 == windowBlocks)
                    firstWindowPeak = windowPeak;

                if (block + 1 == totalBlocks)
                    lastWindowPeak = windowPeak;

                globalPeak = juce::jmax(globalPeak, windowPeak);
                windowPeak = 0.0f;
            }
        }

        // Read the end position BEFORE stopping: the
        // transport's stop() rewinds to zero by design.
        const double finalPosition = transport.getPositionInSeconds();

        engine.stopPlayback();

        const double wallSeconds =
            std::chrono::duration<double>(
                std::chrono::steady_clock::now() - wallStart)
                .count();

        engine.audioDeviceStopped();

        std::cout << "LONG: blocks=" << totalBlocks
                  << " wall=" << wallSeconds << " s"
                  << " globalPeak=" << globalPeak
                  << " firstWindowPeak=" << firstWindowPeak
                  << " lastWindowPeak=" << lastWindowPeak
                  << " finalPosition=" << finalPosition << " s"
                  << " nonFinite=" << nonFiniteSamples
                  << " silentWindows=" << silentWindows << '\n';

        expect(nonFiniteSamples == 0,
               "LONG: no NaN or Inf sample may appear in ten "
               "minutes of output");
        expect(silentWindows == 0,
               "LONG: every ~10 s window must stay non-silent");
        expect(globalPeak > 0.1f,
               "LONG: the session must render real level");
        expect(globalPeak < 4.0f,
               "LONG: levels must stay bounded (no runaway)");
        expect(lastWindowPeak > 0.01f &&
               lastWindowPeak < firstWindowPeak * 4.0f + 0.5f,
               "LONG: the last window must sound at a level "
               "comparable to the first (no runaway, no decay "
               "to silence)");
        expect(std::abs(finalPosition - 600.0) < 0.05,
               "LONG: the transport must end at the rendered "
               "sample count (600 s)");

        trackFileA.deleteFile();
        trackFileB.deleteFile();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    testPerformanceBudget();
    testLongSessionStability();

    if (failures == 0)
        std::cout << "All performance tests passed\n";

    return failures == 0 ? 0 : 1;
}
