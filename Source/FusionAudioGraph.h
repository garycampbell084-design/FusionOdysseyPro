#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>

//==============================================================================
// FusionAudioGraph (Step 46, corrected in Step 56)
//
// The unified final stage of the audio pipeline. AudioEngine routes
// every playback block through this graph (playback engine -> mixer ->
// graph); there is no bypass path. The graph optionally hosts one
// juce::AudioProcessor and applies the master volume / mute that the
// UI controls, and publishes the input/output peaks the UI reads.
//
// PROCESSOR INSTALL CONTRACT (Step 56)
// ------------------------------------
// The graph has two lifecycle states: Unprepared and Prepared
// (prepare() moves it to Prepared, release() back to Unprepared).
// setProcessor() follows the juce::AudioProcessorPlayer convention:
//
//   - It may be called from any thread EXCEPT the audio thread, in
//     either lifecycle state, as long as playback is stopped.
//   - If the graph is Prepared, the new processor is prepared
//     synchronously (prepareToPlay with the graph's current sample
//     rate and block size) BEFORE it is published, so installation
//     while prepared just works - there is no "must be unprepared
//     first" restriction. If the graph is Unprepared, the processor
//     is stored and prepared by the next prepare() call.
//   - Publication is an atomic shared_ptr swap (the same snapshot
//     pattern AudioPlaybackEngine uses for its clip list): the audio
//     thread loads the current processor once per block and never
//     takes a lock, so an install can never block or corrupt a
//     running block. The replaced processor is released when the
//     last in-flight block lets go of it.
//   - setProcessor() returns false ONLY while playing: swapping the
//     sounding processor mid-stream would drop its state (notes,
//     tails) with an audible glitch, so the transport must be
//     stopped first. Passing nullptr uninstalls the processor.
//
// prepare()/release() are device-lifecycle calls (AudioEngine's
// audioDeviceAboutToStart/audioDeviceStopped): call them with the
// transport stopped, never from the audio thread.
//
// The old unused juce::AudioProcessorPlayer member was removed in
// Step 56: AudioProcessorPlayer is a device-callback host, which is
// AudioEngine's job; the graph only needs the install/prepare
// convention above, implemented directly.
//==============================================================================
class FusionAudioGraph
{
public:
    FusionAudioGraph();
    ~FusionAudioGraph();

    // Prepare the graph before audio playback begins.
    void prepare(double sampleRate,
                 int maximumBlockSize,
                 int outputChannels);

    // Release audio resources.
    void release();

    // Main audio processing entry point.
    void processBlock(juce::AudioBuffer<float>& buffer,
                      juce::MidiBuffer& midiMessages);

    // Transport controls.
    void setPlaying(bool shouldPlay);
    bool isPlaying() const;

    // Master controls.
    void setMasterVolume(float volume);
    float getMasterVolume() const;

    void setMasterMuted(bool shouldMute);
    bool isMasterMuted() const;

    // Audio input monitoring.
    float getInputPeak() const;
    float getOutputPeak() const;

    // MIDI input/output access.
    void setMidiEnabled(bool enabled);
    bool isMidiEnabled() const;

    // Graph status.
    bool isPrepared() const;
    double getSampleRate() const;

    // Install (or, with nullptr, uninstall) the hosted processor.
    // See the contract above: works in either lifecycle state while
    // the transport is stopped; returns false while playing.
    bool setProcessor(
        std::unique_ptr<juce::AudioProcessor> processor);

    // The currently installed processor, if any. The returned
    // shared_ptr keeps it alive while the caller inspects it.
    std::shared_ptr<juce::AudioProcessor> getProcessor() const;

private:
    void updateMeters(
        const juce::AudioBuffer<float>& buffer);

    // Published with std::atomic_load / std::atomic_store (the
    // C++17 shared_ptr atomic free functions, as in
    // AudioPlaybackEngine) so the audio thread never locks.
    mutable std::shared_ptr<juce::AudioProcessor> processor;

    std::atomic<bool> playing { false };
    std::atomic<bool> prepared { false };
    std::atomic<bool> masterMuted { false };
    std::atomic<bool> midiEnabled { true };

    std::atomic<float> masterVolume { 1.0f };
    std::atomic<float> inputPeak { 0.0f };
    std::atomic<float> outputPeak { 0.0f };

    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    int currentOutputChannels = 2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        FusionAudioGraph
    )
};
