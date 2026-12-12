#include "MultitrackRecorder.h"

#include "IOPathResolver.h"

MultitrackRecorder::MultitrackRecorder() = default;

MultitrackRecorder::~MultitrackRecorder()
{
    stopRecording();
}

//==============================================================================
// Start / stop (control thread)
//==============================================================================

bool MultitrackRecorder::startRecording(
    const std::vector<TrackRequest>& requests,
    const IOConfiguration& configuration,
    double sampleRate,
    int maximumBlockSize)
{
    lastError.clear();
    writeErrorSeen.store(false);
    completedTakes.clear();

    if (isRecording())
    {
        lastError = "Multitrack recording is already active.";
        return false;
    }

    stopRecording();

    if (requests.empty())
    {
        lastError = "No tracks to record.";
        return false;
    }

    if (maximumBlockSize < 1)
    {
        lastError = "Invalid block size.";
        return false;
    }

    IOPathResolver resolver;
    resolver.setConfiguration(configuration);

    // Input paths already handed out by auto-assignment in this
    // start, so two unassigned tracks never share one path.
    juce::StringArray autoAssignedPaths;

    for (const auto& request : requests)
    {
        juce::String pathName = request.inputPathName;
        int firstChannel = -1;
        int channelCount = 0;

        if (pathName.isNotEmpty())
        {
            if (!resolver.resolveInputPath(
                    pathName, firstChannel, channelCount))
            {
                lastError =
                    "Input path '" + pathName + "' for track " +
                    request.trackId +
                    " is not an active input path in I/O Setup.";

                stopAllRecorders();
                tracks.clear();
                return false;
            }
        }
        else
        {
            // Auto-assign: the first active input path (in I/O
            // Setup order) not already auto-assigned in this
            // start. Explicitly assigned paths do not consume
            // from this pool - an explicit choice always wins.
            bool found = false;

            for (int i = 0; i < configuration.getNumInputs(); ++i)
            {
                const auto path = configuration.getInput(i);

                if (!path.active ||
                    autoAssignedPaths.contains(path.name))
                    continue;

                if (resolver.resolveInputPath(
                        path.name, firstChannel, channelCount))
                {
                    pathName = path.name;
                    autoAssignedPaths.add(path.name);
                    found = true;
                    break;
                }
            }

            if (!found)
            {
                lastError =
                    "No unused active input path in I/O Setup "
                    "for track " + request.trackId + ".";

                stopAllRecorders();
                tracks.clear();
                return false;
            }
        }

        auto trackRecorder = std::make_unique<TrackRecorder>();
        trackRecorder->trackId = request.trackId;
        trackRecorder->file = request.destination;
        trackRecorder->channelCount = channelCount;

        for (int c = 0; c < channelCount; ++c)
            trackRecorder->deviceChannels.push_back(firstChannel + c);

        trackRecorder->scratch.setSize(
            juce::jmax(1, channelCount), maximumBlockSize);
        trackRecorder->recorder = std::make_unique<RecordingEngine>();

        if (!trackRecorder->recorder->startRecording(
                request.destination, sampleRate, channelCount))
        {
            lastError =
                "Could not start recording for track " +
                request.trackId + ": " +
                trackRecorder->recorder->getLastError();

            stopAllRecorders();
            tracks.clear();
            return false;
        }

        tracks.push_back(std::move(trackRecorder));
    }

    samplesSubmitted.store(0);

    // Open the gate last: processCallback only fans out while
    // accepting, and AudioEngine only calls it while its own
    // recording flag is on (the session sets that after this
    // returns), so every recorder sees the same first block.
    accepting.store(true);
    recording.store(true);

    return true;
}

void MultitrackRecorder::stopRecording()
{
    // Close the gate and drain any callback already inside
    // processCallback before touching a recorder (the same
    // discipline RecordingEngine uses for its writer).
    accepting.store(false);

    while (callbacksInFlight.load() > 0)
        juce::Thread::sleep(1);

    const bool wasRecording = recording.exchange(false);

    if (wasRecording || !tracks.empty())
    {
        completedTakes.clear();

        for (auto& track : tracks)
        {
            track->recorder->stopRecording();

            if (track->recorder->hasWriteError())
                writeErrorSeen.store(true);

            CompletedTake take;
            take.trackId = track->trackId;
            take.file = track->file;
            take.channelCount = track->channelCount;
            take.samplesRecorded = samplesSubmitted.load();

            completedTakes.push_back(take);
        }
    }

    tracks.clear();
}

void MultitrackRecorder::stopAllRecorders()
{
    for (auto& track : tracks)
        track->recorder->stopRecording();
}

bool MultitrackRecorder::isRecording() const
{
    return recording.load();
}

bool MultitrackRecorder::hasWriteError() const
{
    if (writeErrorSeen.load())
        return true;

    for (const auto& track : tracks)
        if (track != nullptr && track->recorder != nullptr &&
            track->recorder->hasWriteError())
            return true;

    return false;
}

std::vector<MultitrackRecorder::CompletedTake>
MultitrackRecorder::getCompletedTakes() const
{
    return completedTakes;
}

juce::String MultitrackRecorder::getLastError() const
{
    return lastError;
}

//==============================================================================
// Audio thread
//==============================================================================

void MultitrackRecorder::processCallback(
    const float* const* inputChannelData,
    int numInputChannels,
    int numSamples)
{
    if (!accepting.load())
        return;

    callbacksInFlight.fetch_add(1);

    // Re-check after registering: stopRecording may have closed
    // the gate and be waiting for this counter to drain.
    if (!accepting.load())
    {
        callbacksInFlight.fetch_sub(1);
        return;
    }

    if (inputChannelData != nullptr && numSamples > 0)
    {
        for (auto& track : tracks)
        {
            const int capacity = track->scratch.getNumSamples();

            if (capacity <= 0)
                continue;

            for (int offset = 0; offset < numSamples;
                 offset += capacity)
            {
                const int chunk =
                    juce::jmin(capacity, numSamples - offset);

                for (int c = 0; c < track->channelCount; ++c)
                {
                    const int deviceChannel =
                        track->deviceChannels[(size_t) c];

                    if (deviceChannel >= 0 &&
                        deviceChannel < numInputChannels &&
                        inputChannelData[deviceChannel] != nullptr)
                    {
                        track->scratch.copyFrom(
                            c, 0,
                            inputChannelData[deviceChannel] + offset,
                            chunk);
                    }
                    else
                    {
                        track->scratch.clear(c, 0, chunk);
                    }
                }

                juce::AudioBuffer<float> view(
                    track->scratch.getArrayOfWritePointers(),
                    track->channelCount,
                    chunk
                );

                track->recorder->processAudio(view, chunk);
            }
        }

        samplesSubmitted.fetch_add(numSamples);
    }

    callbacksInFlight.fetch_sub(1);
}
