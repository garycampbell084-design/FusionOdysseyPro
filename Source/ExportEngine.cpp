#include "ExportEngine.h"

ExportEngine::ExportEngine()
{
}

// General export selector
bool ExportEngine::exportAudio(
    const juce::AudioBuffer<float>& buffer,
    const juce::File& destination,
    double sampleRate,
    int bitDepth,
    const juce::String& format)
{
    if (format.equalsIgnoreCase("WAV"))
        return exportWAV(buffer, destination, sampleRate, bitDepth);

    if (format.equalsIgnoreCase("FLAC"))
        return exportFLAC(buffer, destination, sampleRate, bitDepth);

    if (format.equalsIgnoreCase("MP3"))
        return exportMP3(buffer, destination, sampleRate);

    lastError = "Unsupported export format";
    return false;
}

// WAV export
bool ExportEngine::exportWAV(
    const juce::AudioBuffer<float>& buffer,
    const juce::File& destination,
    double sampleRate,
    int bitDepth)
{
    juce::WavAudioFormat wavFormat;

    return writeAudioFile(
        buffer,
        destination,
        sampleRate,
        bitDepth,
        wavFormat
    );
}

// FLAC export
bool ExportEngine::exportFLAC(
    const juce::AudioBuffer<float>& buffer,
    const juce::File& destination,
    double sampleRate,
    int bitDepth)
{
    juce::FlacAudioFormat flacFormat;

    return writeAudioFile(
        buffer,
        destination,
        sampleRate,
        bitDepth,
        flacFormat
    );
}

// MP3 export
bool ExportEngine::exportMP3(
    const juce::AudioBuffer<float>& buffer,
    const juce::File& destination,
    double sampleRate)
{
    juce::ignoreUnused(buffer);
    juce::ignoreUnused(destination);
    juce::ignoreUnused(sampleRate);

    lastError =
        "MP3 export requires a separately configured MP3 encoder. "
        "Use WAV or FLAC export until an encoder is integrated.";

    return false;
}

// Shared audio writer
bool ExportEngine::writeAudioFile(
    const juce::AudioBuffer<float>& buffer,
    const juce::File& destination,
    double sampleRate,
    int bitDepth,
    juce::AudioFormat& format)
{
    if (buffer.getNumSamples() <= 0 ||
        buffer.getNumChannels() <= 0)
    {
        lastError = "Audio buffer is empty";
        return false;
    }

    if (sampleRate <= 0.0)
    {
        lastError = "Invalid sample rate";
        return false;
    }

    if (bitDepth != 16 &&
        bitDepth != 24 &&
        bitDepth != 32)
    {
        lastError = "Unsupported bit depth";
        return false;
    }

    if (destination.existsAsFile() &&
        !destination.deleteFile())
    {
        lastError = "Unable to replace destination file";
        return false;
    }

    // JUCE 9's createWriterFor takes unique_ptr<OutputStream>& - declare
    // the stream as the base type so the overload binds.
    std::unique_ptr<juce::OutputStream> outputStream =
        destination.createOutputStream();

    if (outputStream == nullptr)
    {
        lastError = "Unable to create destination file";
        return false;
    }

    juce::AudioFormatWriterOptions options =
        juce::AudioFormatWriterOptions()
            .withSampleRate(sampleRate)
            .withNumChannels(buffer.getNumChannels())
            .withBitsPerSample(bitDepth);

    auto writer = format.createWriterFor(
        outputStream,
        options
    );

    if (writer == nullptr)
    {
        lastError = "Unable to create audio format writer";
        return false;
    }

    const bool success = writer->writeFromAudioSampleBuffer(
        buffer,
        0,
        buffer.getNumSamples()
    );

    writer.reset();

    if (!success)
    {
        lastError = "Audio export failed";
        return false;
    }

    lastError.clear();

    juce::Logger::writeToLog(
        "FusionOdysseyPro export completed: " +
        destination.getFullPathName()
    );

    return true;
}

// Last error
juce::String ExportEngine::getLastError() const
{
    return lastError;
}
