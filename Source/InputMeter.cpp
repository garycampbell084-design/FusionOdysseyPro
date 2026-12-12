#include "InputMeter.h"
#include <cmath>
#include <algorithm>

InputMeter::InputMeter(AudioEngine& engine)
    : audioEngine(engine)
{
    addAndMakeVisible(resetButton);

    resetButton.onClick = [this]()
    {
        resetClipping();
    };

    startTimerHz(30);
}

InputMeter::~InputMeter()
{
    stopTimer();
}

void InputMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds();

    g.fillAll(juce::Colour::fromRGB(27, 30, 36));

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(15.0f, juce::Font::bold));
    g.drawText(
        "AUDIO INPUT LEVELS",
        12,
        5,
        200,
        24,
        juce::Justification::centredLeft
    );

    auto meterArea = area.reduced(12);
    meterArea.removeFromTop(32);

    const int rowHeight = juce::jmax(
        22,
        meterArea.getHeight() / juce::jmax(1, channelCount)
    );

    for (int channel = 0; channel < channelCount; ++channel)
    {
        auto row = meterArea.removeFromTop(rowHeight);

        drawChannelMeter(
            g,
            channel,
            row.reduced(0, 2)
        );
    }
}

void InputMeter::resized()
{
    resetButton.setBounds(
        getWidth() - 105,
        5,
        92,
        25
    );
}

void InputMeter::timerCallback()
{
    for (int channel = 0; channel < channelCount; ++channel)
    {
        const float currentPeak =
            audioEngine.getInputPeak(channel);

        if (currentPeak >= peakHold[channel])
        {
            peakHold[channel] = currentPeak;
            peakHoldCounter[channel] = 30;
        }
        else if (peakHoldCounter[channel] > 0)
        {
            --peakHoldCounter[channel];
        }
        else
        {
            peakHold[channel] *= 0.97f;

            if (peakHold[channel] < 0.001f)
                peakHold[channel] = 0.0f;
        }
    }

    repaint();
}

void InputMeter::setChannelCount(int numberOfChannels)
{
    channelCount = juce::jlimit(
        1,
        maximumChannels,
        numberOfChannels
    );

    repaint();
}

void InputMeter::resetClipping()
{
    audioEngine.resetAllInputClipping();

    for (int channel = 0; channel < maximumChannels; ++channel)
    {
        peakHold[channel] = 0.0f;
        peakHoldCounter[channel] = 0;
    }

    repaint();
}

float InputMeter::getDecibels(float linearLevel) const
{
    if (linearLevel <= 0.000001f)
        return -100.0f;

    return 20.0f * std::log10(linearLevel);
}

void InputMeter::drawChannelMeter(
    juce::Graphics& g,
    int channel,
    juce::Rectangle<int> bounds
)
{
    const float peak =
        audioEngine.getInputPeak(channel);

    const float peakDb = getDecibels(peak);

    const float normalizedLevel = juce::jlimit(
        0.0f,
        1.0f,
        (peakDb + 60.0f) / 60.0f
    );

    const float holdDb = getDecibels(peakHold[channel]);

    const float normalizedHold = juce::jlimit(
        0.0f,
        1.0f,
        (holdDb + 60.0f) / 60.0f
    );

    const bool clipping =
        audioEngine.isInputClipping(channel);

    const int labelWidth = 78;
    const int valueWidth = 65;

    auto labelArea = bounds.removeFromLeft(labelWidth);
    auto valueArea = bounds.removeFromRight(valueWidth);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(12.0f, juce::Font::bold));

    g.drawText(
        "INPUT " + juce::String(channel + 1),
        labelArea,
        juce::Justification::centredLeft
    );

    g.drawText(
        peakDb <= -99.0f
            ? "-INF dB"
            : juce::String(peakDb, 1) + " dB",
        valueArea,
        juce::Justification::centredRight
    );

    auto meter = bounds.reduced(2, 5);

    g.setColour(juce::Colour::fromRGB(12, 14, 18));
    g.fillRoundedRectangle(
        meter.toFloat(),
        4.0f
    );

    const float meterWidth =
        static_cast<float>(meter.getWidth());

    const int greenEnd =
        static_cast<int>(meterWidth * 0.70f);

    const int yellowEnd =
        static_cast<int>(meterWidth * 0.90f);

    const int filledWidth =
        static_cast<int>(meterWidth * normalizedLevel);

    if (filledWidth > 0)
    {
        if (filledWidth <= greenEnd)
        {
            g.setColour(juce::Colour::fromRGB(42, 190, 105));
            g.fillRect(
                meter.getX(),
                meter.getY(),
                filledWidth,
                meter.getHeight()
            );
        }
        else
        {
            g.setColour(juce::Colour::fromRGB(42, 190, 105));
            g.fillRect(
                meter.getX(),
                meter.getY(),
                greenEnd,
                meter.getHeight()
            );

            if (filledWidth > greenEnd)
            {
                const int yellowWidth =
                    juce::jmin(
                        filledWidth - greenEnd,
                        yellowEnd - greenEnd
                    );

                g.setColour(juce::Colour::fromRGB(235, 190, 45));
                g.fillRect(
                    meter.getX() + greenEnd,
                    meter.getY(),
                    yellowWidth,
                    meter.getHeight()
                );
            }

            if (filledWidth > yellowEnd)
            {
                g.setColour(juce::Colour::fromRGB(225, 65, 55));
                g.fillRect(
                    meter.getX() + yellowEnd,
                    meter.getY(),
                    filledWidth - yellowEnd,
                    meter.getHeight()
                );
            }
        }
    }

    // Peak-hold indicator.
    const int holdPosition =
        meter.getX() +
        static_cast<int>(meterWidth * normalizedHold);

    if (peakHold[channel] > 0.001f)
    {
        g.setColour(juce::Colours::white);

        g.drawLine(
            static_cast<float>(holdPosition),
            static_cast<float>(meter.getY()),
            static_cast<float>(holdPosition),
            static_cast<float>(meter.getBottom()),
            2.0f
        );
    }

    if (clipping)
    {
        g.setColour(juce::Colours::red);
        g.setFont(juce::Font(11.0f, juce::Font::bold));

        g.drawText(
            "CLIP",
            valueArea,
            juce::Justification::centredRight
        );
    }
}
