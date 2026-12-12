#include "WaveformDisplay.h"
#include <cmath>
#include <algorithm>

WaveformDisplay::WaveformDisplay()
{
    formatManager.registerBasicFormats();

    waveformPeaks.resize(waveformResolution, 0.0f);
    livePeaks.resize(liveBufferSize, 0.0f);

    startTimerHz(30);
}

WaveformDisplay::~WaveformDisplay()
{
    stopTimer();
}

bool WaveformDisplay::loadAudioFile(const juce::File& audioFile)
{
    if (!audioFile.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(audioFile)
    );

    if (reader == nullptr)
        return false;

    const juce::int64 totalSamples = reader->lengthInSamples;

    if (totalSamples <= 0 || reader->numChannels == 0)
        return false;

    std::vector<float> newPeaks(
        waveformResolution,
        0.0f
    );

    constexpr int blockSize = 8192;

    const int channelsToRead =
        juce::jlimit(1, 2, static_cast<int>(reader->numChannels));

    juce::AudioBuffer<float> buffer(
        channelsToRead,
        blockSize
    );

    juce::int64 position = 0;

    while (position < totalSamples)
    {
        const int samplesToRead = static_cast<int>(
            juce::jmin(
                static_cast<juce::int64>(blockSize),
                totalSamples - position
            )
        );

        buffer.clear();

        if (!reader->read(
                &buffer,
                0,
                samplesToRead,
                position,
                true,
                channelsToRead > 1))
        {
            return false;
        }

        for (int i = 0; i < samplesToRead; ++i)
        {
            float peak = 0.0f;

            for (int channel = 0; channel < channelsToRead; ++channel)
            {
                peak = juce::jmax(
                    peak,
                    std::abs(buffer.getSample(channel, i))
                );
            }

            const juce::int64 absolutePosition = position + i;

            const int bucket = juce::jlimit(
                0,
                waveformResolution - 1,
                static_cast<int>(
                    (absolutePosition * waveformResolution) /
                    totalSamples
                )
            );

            newPeaks[static_cast<size_t>(bucket)] =
                juce::jmax(
                    newPeaks[static_cast<size_t>(bucket)],
                    peak
                );
        }

        position += samplesToRead;
    }

    {
        const juce::ScopedLock lock(waveformLock);

        waveformPeaks = std::move(newPeaks);
        loadedFileName = audioFile.getFileName();
        liveMode.store(false);
        playheadPosition.store(0.0);
    }

    repaint();

    return true;
}

void WaveformDisplay::clearWaveform()
{
    const juce::ScopedLock lock(waveformLock);

    std::fill(
        waveformPeaks.begin(),
        waveformPeaks.end(),
        0.0f
    );

    std::fill(
        livePeaks.begin(),
        livePeaks.end(),
        0.0f
    );

    liveWritePosition.store(0);
    playheadPosition.store(0.0);
    loadedFileName.clear();

    repaint();
}

void WaveformDisplay::setWaveformColour(juce::Colour colour)
{
    waveformColour = colour;
    repaint();
}

void WaveformDisplay::setBackgroundColour(juce::Colour colour)
{
    backgroundColour = colour;
    repaint();
}

void WaveformDisplay::setPlayheadPosition(double position)
{
    playheadPosition.store(
        juce::jlimit(0.0, 1.0, position)
    );

    repaint();
}

void WaveformDisplay::setLiveMode(bool enabled)
{
    liveMode.store(enabled);

    if (enabled)
    {
        const juce::ScopedLock lock(waveformLock);

        std::fill(
            livePeaks.begin(),
            livePeaks.end(),
            0.0f
        );

        liveWritePosition.store(0);
    }

    repaint();
}

void WaveformDisplay::addLiveSamples(
    const float* samples,
    int numberOfSamples
)
{
    if (samples == nullptr || numberOfSamples <= 0)
        return;

    if (!liveMode.load())
        return;

    // This initial implementation protects the shared waveform data.
    // Do not call it directly from a real-time audio callback in production.
    const juce::ScopedLock lock(waveformLock);

    for (int i = 0; i < numberOfSamples; ++i)
    {
        const int position =
            liveWritePosition.load();

        livePeaks[static_cast<size_t>(position)] =
            juce::jlimit(0.0f, 1.0f, std::abs(samples[i]));

        liveWritePosition.store(
            (position + 1) % liveBufferSize
        );
    }
}

void WaveformDisplay::setZoom(double zoom)
{
    zoomLevel = juce::jlimit(0.1, 20.0, zoom);
    repaint();
}

void WaveformDisplay::setScrollPosition(double position)
{
    scrollPosition = juce::jlimit(0.0, 1.0, position);
    repaint();
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    g.fillAll(backgroundColour);

    drawCenterLine(g, bounds);

    if (liveMode.load())
        drawLiveWaveform(g, bounds);
    else
        drawWaveform(g, bounds);

    // Draw the playhead.
    const double playhead = playheadPosition.load();

    const int playheadX = juce::jlimit(
        bounds.getX(),
        bounds.getRight() - 1,
        bounds.getX() +
        static_cast<int>(playhead * bounds.getWidth())
    );

    g.setColour(juce::Colours::white.withAlpha(0.9f));

    g.drawLine(
        static_cast<float>(playheadX),
        static_cast<float>(bounds.getY()),
        static_cast<float>(playheadX),
        static_cast<float>(bounds.getBottom()),
        2.0f
    );

    // File name display.
    if (loadedFileName.isNotEmpty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.setFont(11.0f);

        g.drawText(
            loadedFileName,
            bounds.reduced(6, 3),
            juce::Justification::topLeft
        );
    }
}

void WaveformDisplay::resized()
{
    repaint();
}

void WaveformDisplay::timerCallback()
{
    if (liveMode.load())
        repaint();
}

void WaveformDisplay::drawCenterLine(
    juce::Graphics& g,
    juce::Rectangle<int> bounds
)
{
    const float centerY =
        static_cast<float>(bounds.getCentreY());

    g.setColour(centerLineColour);

    g.drawLine(
        static_cast<float>(bounds.getX()),
        centerY,
        static_cast<float>(bounds.getRight()),
        centerY,
        1.0f
    );
}

void WaveformDisplay::drawWaveform(
    juce::Graphics& g,
    juce::Rectangle<int> bounds
)
{
    const juce::ScopedLock lock(waveformLock);

    if (waveformPeaks.empty() || bounds.isEmpty())
        return;

    const int width = bounds.getWidth();
    const float centerY =
        static_cast<float>(bounds.getCentreY());

    const float halfHeight =
        static_cast<float>(bounds.getHeight()) * 0.46f;

    const double visibleFraction = 1.0 / zoomLevel;

    const double start =
        scrollPosition * (1.0 - visibleFraction);

    const double end = start + visibleFraction;

    g.setColour(waveformColour);

    for (int x = 0; x < width; ++x)
    {
        const double fraction =
            static_cast<double>(x) / juce::jmax(1, width - 1);

        const double sourceFraction =
            start + fraction * (end - start);

        const int index = juce::jlimit(
            0,
            waveformResolution - 1,
            static_cast<int>(
                sourceFraction * waveformResolution
            )
        );

        const float amplitude =
            juce::jlimit(
                0.0f,
                1.0f,
                waveformPeaks[static_cast<size_t>(index)]
            );

        const float height = amplitude * halfHeight;

        g.drawLine(
            static_cast<float>(bounds.getX() + x),
            centerY - height,
            static_cast<float>(bounds.getX() + x),
            centerY + height,
            1.0f
        );
    }
}

void WaveformDisplay::drawLiveWaveform(
    juce::Graphics& g,
    juce::Rectangle<int> bounds
)
{
    const juce::ScopedLock lock(waveformLock);

    if (livePeaks.empty() || bounds.isEmpty())
        return;

    const int width = bounds.getWidth();

    const float centerY =
        static_cast<float>(bounds.getCentreY());

    const float halfHeight =
        static_cast<float>(bounds.getHeight()) * 0.46f;

    const int writePosition =
        liveWritePosition.load();

    g.setColour(waveformColour);

    for (int x = 0; x < width; ++x)
    {
        const double fraction =
            static_cast<double>(x) / juce::jmax(1, width - 1);

        const int offset = static_cast<int>(
            fraction * (liveBufferSize - 1)
        );

        const int index =
            (writePosition + offset) % liveBufferSize;

        const float amplitude =
            juce::jlimit(
                0.0f,
                1.0f,
                livePeaks[static_cast<size_t>(index)]
            );

        const float height = amplitude * halfHeight;

        g.drawLine(
            static_cast<float>(bounds.getX() + x),
            centerY - height,
            static_cast<float>(bounds.getX() + x),
            centerY + height,
            1.0f
        );
    }
}
