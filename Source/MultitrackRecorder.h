#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>

#include "IOConfiguration.h"
#include "RecordingEngine.h"

//==============================================================================
// FusionDAW - MultitrackRecorder (Completion Item 2; Step 49
// enhancement, audit item 3)
//
// Per-track recording. Until now the live record path captured
// every active device input into ONE WAV (RecordingEngine fed
// from AudioEngine's capture mapping). This recorder gives each
// armed track its OWN synchronized WAV:
//
//   - One RecordingEngine per armed track, all started before
//     the engine's recording flag goes on and all fed from the
//     same callback blocks, so every take starts at the same
//     transport instant and receives the same number of samples
//     (equal lengths by construction).
//   - Each track records only its resolved input path's
//     channel(s): the path is the track's assigned input path
//     name (DAWTrack::inputPathName) when one is set, otherwise
//     the next unused active input path in I/O Setup order.
//     Resolution goes through IOPathResolver against the
//     session's IOConfiguration - the same named paths the
//     engine consumes.
//   - A path that cannot be resolved fails the whole start
//     cleanly (nothing is left recording) rather than silently
//     recording the wrong input.
//
// AudioEngine feeds it from the callback (see
// AudioEngine::setMultitrackRecorder); when it is recording it
// takes over the recording branch and the single all-inputs
// recorder is not fed. The single-take path is untouched and
// still serves the no-armed-track case and the standalone
// engine configuration.
//
// Threading mirrors RecordingEngine's proven pattern: start and
// stop run on the control thread; processCallback runs on the
// audio thread and only copies into preallocated per-track
// scratch buffers. stopRecording closes an acceptance gate and
// drains in-flight callbacks before any recorder is stopped, so
// no callback can touch a recorder being torn down.
//==============================================================================

class MultitrackRecorder
{
public:
    struct TrackRequest
    {
        juce::String trackId;

        // The track's assigned I/O Setup input path name; empty
        // means auto-assign the next unused active input path.
        juce::String inputPathName;

        // Created exclusively by the track's RecordingEngine -
        // must not already exist.
        juce::File destination;
    };

    struct CompletedTake
    {
        juce::String trackId;
        juce::File file;
        int channelCount = 0;

        // Samples every track received (identical for all takes
        // of one pass - they were fed from the same blocks).
        juce::int64 samplesRecorded = 0;
    };

    MultitrackRecorder();
    ~MultitrackRecorder();

    // Resolves every request's input path, creates and starts
    // one RecordingEngine per track. On any failure everything
    // started is stopped again and false is returned with
    // getLastError() set - a partial multitrack take never
    // survives a failed start.
    bool startRecording(
        const std::vector<TrackRequest>& requests,
        const IOConfiguration& configuration,
        double sampleRate,
        int maximumBlockSize
    );

    void stopRecording();

    bool isRecording() const;
    bool hasWriteError() const;

    // Audio thread. Fans the device input out to every track
    // recorder, each receiving only its own path's channels
    // (silence for channels the device does not provide).
    void processCallback(
        const float* const* inputChannelData,
        int numInputChannels,
        int numSamples
    );

    // Valid after stopRecording(), until the next start.
    std::vector<CompletedTake> getCompletedTakes() const;

    juce::String getLastError() const;

private:
    struct TrackRecorder
    {
        juce::String trackId;
        juce::File file;
        std::vector<int> deviceChannels;
        int channelCount = 0;
        std::unique_ptr<RecordingEngine> recorder;
        juce::AudioBuffer<float> scratch;
    };

    std::vector<std::unique_ptr<TrackRecorder>> tracks;
    std::vector<CompletedTake> completedTakes;

    std::atomic<bool> recording { false };
    std::atomic<bool> accepting { false };
    std::atomic<int> callbacksInFlight { 0 };
    std::atomic<juce::int64> samplesSubmitted { 0 };
    std::atomic<bool> writeErrorSeen { false };

    juce::String lastError;

    void stopAllRecorders();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultitrackRecorder)
};
