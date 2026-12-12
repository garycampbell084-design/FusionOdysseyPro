#include "RenderEngine.h"
#include "Arrangement.h"
#include "ExportEngine.h"

#include <cmath>

//==============================================================================
// Constructor
//==============================================================================

RenderEngine::RenderEngine()
{
}

//==============================================================================
// Render the arrangement's audio regions to a stereo file
//==============================================================================

bool RenderEngine::renderArrangement(
    const Arrangement& arrangement,
    double sampleRate,
    int bitDepth,
    const juce::File& destination)
{
    lastError.clear();

    if (sampleRate <= 0.0)
    {
        lastError = "Invalid render sample rate.";
        return false;
    }

    if (bitDepth != 16 && bitDepth != 24 && bitDepth != 32)
    {
        lastError = "Invalid render bit depth.";
        return false;
    }

    if (destination == juce::File())
    {
        lastError = "Invalid render destination.";
        return false;
    }

    const double tempo = arrangement.getTempo();

    if (tempo <= 0.0)
    {
        lastError = "Invalid arrangement tempo.";
        return false;
    }

    const double secondsPerBeat = 60.0 / tempo;

    const auto& regions = arrangement.getRegions();

    // Total timeline length comes from the furthest region end.
    double endBeat = 0.0;

    for (const auto& region : regions)
        endBeat = juce::jmax(endBeat, region.startBeat + region.lengthBeats);

    const int totalSamples = static_cast<int>(
        std::ceil(endBeat * secondsPerBeat * sampleRate)
    );

    if (totalSamples < 1)
    {
        lastError = "No audio regions to render.";
        return false;
    }

    juce::AudioBuffer<float> output(2, totalSamples);
    output.clear();

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    bool renderedAnyAudio = false;

    for (const auto& region : regions)
    {
        // MIDI regions, muted regions: not rendered by this engine yet.
        if (region.muted || region.type != RegionType::Audio)
            continue;

        std::unique_ptr<juce::AudioFormatReader> reader(
            formatManager.createReaderFor(region.sourceFile)
        );

        if (reader == nullptr)
        {
            lastError =
                "Could not read audio file: " +
                region.sourceFile.getFullPathName();

            return false;
        }

        const double fileRate = reader->sampleRate;
        const int sourceChannels = juce::jmax(1, (int) reader->numChannels);
        const int sourceLength = (int) reader->lengthInSamples;

        if (fileRate <= 0.0 || sourceLength < 1)
        {
            lastError =
                "Audio file is empty: " +
                region.sourceFile.getFullPathName();

            return false;
        }

        juce::AudioBuffer<float> source(sourceChannels, sourceLength);

        if (!reader->read(&source, 0, sourceLength, 0, true, true))
        {
            lastError =
                "Could not decode audio file: " +
                region.sourceFile.getFullPathName();

            return false;
        }

        const int destStart = (int) std::llround(
            region.startBeat * secondsPerBeat * sampleRate
        );

        const int regionSamples = (int) std::llround(
            region.lengthBeats * secondsPerBeat * sampleRate
        );

        const double sourceStart =
            region.sourceOffsetSeconds * fileRate;

        const double rateRatio = fileRate / sampleRate;

        for (int i = 0; i < regionSamples; ++i)
        {
            const int destIndex = destStart + i;

            if (destIndex < 0)
                continue;

            if (destIndex >= totalSamples)
                break;

            const double sourcePosition =
                sourceStart + (i * rateRatio);

            if (sourcePosition < 0.0)
                continue;

            if (sourcePosition >= (double) sourceLength)
                break;

            const int index0 = (int) std::floor(sourcePosition);
            const int index1 = juce::jmin(index0 + 1, sourceLength - 1);
            const float fraction =
                (float) (sourcePosition - (double) index0);

            for (int channel = 0; channel < sourceChannels; ++channel)
            {
                const float s0 = source.getSample(channel, index0);
                const float s1 = source.getSample(channel, index1);
                const float value = s0 + (fraction * (s1 - s0));

                if (sourceChannels == 1)
                {
                    // Mono sources render to both output channels.
                    output.addSample(0, destIndex, value);
                    output.addSample(1, destIndex, value);
                }
                else
                {
                    output.addSample(
                        juce::jmin(channel, 1),
                        destIndex,
                        value
                    );
                }
            }
        }

        renderedAnyAudio = true;
    }

    if (!renderedAnyAudio)
    {
        lastError = "No audio regions to render.";
        return false;
    }

    // Write through the ExportEngine: WAV or FLAC by extension.
    ExportEngine exporter;

    const juce::String format =
        destination.getFileExtension().toLowerCase() == ".flac"
            ? "flac"
            : "wav";

    if (!exporter.exportAudio(
            output,
            destination,
            sampleRate,
            bitDepth,
            format))
    {
        lastError = exporter.getLastError();
        return false;
    }

    return true;
}

//==============================================================================
// Last error
//==============================================================================

juce::String RenderEngine::getLastError() const
{
    return lastError;
}
