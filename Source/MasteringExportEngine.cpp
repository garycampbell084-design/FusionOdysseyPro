#include "MasteringExportEngine.h"

#include <cmath>

MasteringExportEngine::MasteringExportEngine() = default;

//==============================================================================
// Master section
//==============================================================================

void MasteringExportEngine::setMasterGainDb(double gainDb)
{
    masterGainDb = juce::jlimit(-24.0, 24.0, gainDb);
}

double MasteringExportEngine::getMasterGainDb() const
{
    return masterGainDb;
}

void MasteringExportEngine::setCeilingDb(double newCeilingDb)
{
    ceilingDb = juce::jlimit(-12.0, 0.0, newCeilingDb);
}

double MasteringExportEngine::getCeilingDb() const
{
    return ceilingDb;
}

void MasteringExportEngine::applyMasterSection(
    juce::AudioBuffer<float>& buffer)
{
    buffer.applyGain(
        juce::Decibels::decibelsToGain(
            static_cast<float>(masterGainDb)));

    if (buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
        return;

    // The Step 33 lookahead limiter, prepared fresh for this
    // (offline, whole-mix) buffer - its processBlock accepts any
    // block length, and its safety clamp keeps the ceiling a
    // guarantee rather than a goal.
    limiter.setCeiling(static_cast<float>(ceilingDb));

    if (limiter.prepare(limiterSampleRate,
                        buffer.getNumSamples(),
                        buffer.getNumChannels()))
        limiter.processBlock(buffer);
}

//==============================================================================
// Mix export
//==============================================================================

bool MasteringExportEngine::exportMix(
    const Arrangement& arrangement,
    const juce::File& destination,
    double sampleRate,
    int bitDepth)
{
    lastError.clear();

    juce::AudioBuffer<float> mix;
    double renderedRate = 0.0;

    if (!renderToBuffer(arrangement, sampleRate, mix, renderedRate))
        return false;

    limiterSampleRate = renderedRate;
    applyMasterSection(mix);

    const juce::String format =
        destination.getFileExtension().toLowerCase() == ".flac"
            ? "flac"
            : "wav";

    if (!exportEngine.exportAudio(
            mix, destination, renderedRate, bitDepth, format))
    {
        lastError = exportEngine.getLastError();
        return false;
    }

    return true;
}

//==============================================================================
// Stems
//==============================================================================

bool MasteringExportEngine::exportStems(
    const Arrangement& arrangement,
    const juce::File& outputDirectory,
    juce::StringArray& createdFiles,
    double sampleRate,
    int bitDepth)
{
    lastError.clear();
    createdFiles.clear();

    if (outputDirectory == juce::File())
    {
        lastError = "Invalid stem output directory.";
        return false;
    }

    outputDirectory.createDirectory();

    // Group the regions by track, preserving first-seen order.
    juce::Array<juce::Uuid> trackIds;

    for (const auto& region : arrangement.getRegions())
    {
        if (!trackIds.contains(region.trackID))
            trackIds.add(region.trackID);
    }

    if (trackIds.isEmpty())
    {
        lastError = "No regions to export as stems.";
        return false;
    }

    juce::StringArray skippedTracks;

    for (const auto& trackId : trackIds)
    {
        Arrangement stemArrangement;
        stemArrangement.setTempo(arrangement.getTempo());
        stemArrangement.setTimeSignature(
            arrangement.getTimeSignatureNumerator(),
            arrangement.getTimeSignatureDenominator()
        );

        for (const auto& region : arrangement.getRegions())
        {
            if (region.trackID != trackId)
                continue;

            if (region.type != RegionType::Audio)
                continue;

            const auto regionId = stemArrangement.addAudioRegion(
                region.trackID,
                region.name,
                region.sourceFile,
                region.startBeat,
                region.lengthBeats
            );

            if (regionId == juce::Uuid::null())
                continue;

            stemArrangement.setAudioSourceOffset(
                regionId, region.sourceOffsetSeconds);

            stemArrangement.setRegionMuted(regionId, region.muted);
        }

        const juce::File stemFile = outputDirectory.getChildFile(
            "stem_" +
            trackId.toString().substring(0, 8) +
            ".wav"
        );

        stemFile.deleteFile();

        if (!renderEngine.renderArrangement(
                stemArrangement, sampleRate, bitDepth, stemFile))
        {
            // A track whose regions are all muted (or MIDI-only)
            // has nothing to render - note it and keep going.
            skippedTracks.add(
                trackId.toString().substring(0, 8) +
                " (" + renderEngine.getLastError() + ")");

            continue;
        }

        createdFiles.add(stemFile.getFullPathName());
    }

    if (createdFiles.isEmpty())
    {
        lastError =
            "No stems could be rendered." +
            (skippedTracks.isEmpty()
                 ? juce::String()
                 : " Skipped: " + skippedTracks.joinIntoString("; "));

        return false;
    }

    if (!skippedTracks.isEmpty())
    {
        lastError =
            "Some tracks were skipped: " +
            skippedTracks.joinIntoString("; ");
    }

    return true;
}

//==============================================================================
// MIDI export
//==============================================================================

bool MasteringExportEngine::exportMidiFile(
    const juce::MidiMessageSequence& beatSequence,
    double tempoBpm,
    const juce::File& destination)
{
    lastError.clear();

    if (tempoBpm <= 0.0)
    {
        lastError = "Invalid tempo for MIDI export.";
        return false;
    }

    if (destination == juce::File())
    {
        lastError = "Invalid MIDI destination.";
        return false;
    }

    constexpr int ticksPerQuarterNote = 480;

    // Convert beat timestamps to ticks on a copy.
    juce::MidiMessageSequence tickSequence;

    const int microsecondsPerQuarter = static_cast<int>(
        std::llround(60000000.0 / tempoBpm));

    auto tempoEvent =
        juce::MidiMessage::tempoMetaEvent(microsecondsPerQuarter);
    tempoEvent.setTimeStamp(0.0);
    tickSequence.addEvent(tempoEvent);

    double lastTick = 0.0;

    for (int i = 0; i < beatSequence.getNumEvents(); ++i)
    {
        const auto* event = beatSequence.getEventPointer(i);

        if (event == nullptr)
            continue;

        auto message = event->message;

        const double tick =
            std::round(
                message.getTimeStamp() * ticksPerQuarterNote);

        message.setTimeStamp(tick);
        lastTick = juce::jmax(lastTick, tick);

        tickSequence.addEvent(message);
    }

    auto endEvent = juce::MidiMessage::endOfTrack();
    endEvent.setTimeStamp(lastTick);
    tickSequence.addEvent(endEvent);

    tickSequence.sort();
    tickSequence.updateMatchedPairs();

    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(ticksPerQuarterNote);
    midiFile.addTrack(tickSequence);

    destination.getParentDirectory().createDirectory();
    destination.deleteFile();

    std::unique_ptr<juce::OutputStream> stream =
        destination.createOutputStream();

    if (stream == nullptr)
    {
        lastError =
            "Could not create the MIDI file: " +
            destination.getFullPathName();

        return false;
    }

    if (!midiFile.writeTo(*stream))
    {
        lastError =
            "Could not write the MIDI file: " +
            destination.getFullPathName();

        return false;
    }

    stream->flush();
    return true;
}

//==============================================================================
// MP3 export (ffmpeg only - never faked)
//==============================================================================

bool MasteringExportEngine::exportMP3(
    const Arrangement& arrangement,
    const juce::File& destination,
    double sampleRate)
{
    lastError.clear();

    const juce::String ffmpeg = findFFmpeg();

    if (ffmpeg.isEmpty())
    {
        lastError =
            "MP3 export requires ffmpeg on the system PATH. "
            "Use WAV or FLAC export until ffmpeg is installed.";

        return false;
    }

    const juce::File tempWav = juce::File::getSpecialLocation(
        juce::File::tempDirectory)
        .getChildFile("FusionDAW_mp3_render.wav");

    tempWav.deleteFile();

    if (!exportMix(arrangement, tempWav, sampleRate, 16))
    {
        // exportMix has already set lastError.
        return false;
    }

    destination.getParentDirectory().createDirectory();
    destination.deleteFile();

    juce::ChildProcess process;

    const juce::StringArray arguments {
        ffmpeg,
        "-y",
        "-loglevel", "error",
        "-i", tempWav.getFullPathName(),
        "-codec:a", "libmp3lame",
        "-q:a", "2",
        destination.getFullPathName()
    };

    bool converted = false;

    if (process.start(arguments))
        converted = process.waitForProcessToFinish(120000) &&
                    process.getExitCode() == 0 &&
                    destination.existsAsFile();

    tempWav.deleteFile();

    if (!converted)
    {
        lastError = "ffmpeg failed to convert the mix to MP3.";
        return false;
    }

    return true;
}

juce::String MasteringExportEngine::getLastError() const
{
    return lastError;
}

//==============================================================================
// Helpers
//==============================================================================

bool MasteringExportEngine::renderToBuffer(
    const Arrangement& arrangement,
    double sampleRate,
    juce::AudioBuffer<float>& resultBuffer,
    double& resultSampleRate)
{
    const juce::File tempFile = juce::File::getSpecialLocation(
        juce::File::tempDirectory)
        .getChildFile("FusionDAW_mix_render.wav");

    tempFile.deleteFile();

    if (!renderEngine.renderArrangement(
            arrangement, sampleRate, 24, tempFile))
    {
        lastError = renderEngine.getLastError();
        return false;
    }

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(tempFile));

    if (reader == nullptr)
    {
        lastError = "Could not read back the rendered mix.";
        tempFile.deleteFile();
        return false;
    }

    resultSampleRate = reader->sampleRate;

    resultBuffer.setSize(
        static_cast<int>(reader->numChannels),
        static_cast<int>(reader->lengthInSamples)
    );

    const bool readOk = reader->read(
        &resultBuffer,
        0,
        static_cast<int>(reader->lengthInSamples),
        0,
        true,
        true
    );

    reader.reset();
    tempFile.deleteFile();

    if (!readOk)
    {
        lastError = "Could not decode the rendered mix.";
        return false;
    }

    return true;
}

juce::String MasteringExportEngine::findFFmpeg() const
{
#if JUCE_WINDOWS
    const juce::String finder = "where";
#else
    const juce::String finder = "which";
#endif

    juce::ChildProcess process;

    if (!process.start(
            juce::StringArray { finder, "ffmpeg" }))
        return {};

    const juce::String output = process.readAllProcessOutput();

    process.waitForProcessToFinish(10000);

    // The finder reports "not found" on its error output with a
    // non-zero exit code - only trust a successful run, and only
    // trust a line that names a file which actually exists.
    if (process.getExitCode() != 0)
        return {};

    const auto lines =
        juce::StringArray::fromLines(output);

    for (const auto& line : lines)
    {
        const auto candidate = line.trim();

        if (candidate.isNotEmpty() &&
            juce::File(candidate).existsAsFile())
            return candidate;
    }

    return {};
}
