#include "WaveformTrack.h"

WaveformTrack::WaveformTrack(
    const juce::String& name,
    TrackType type
)
    : trackName(name),
      trackType(type)
{
    // Track name.
    nameLabel.setText(trackName, juce::dontSendNotification);
    nameLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white
    );
    nameLabel.setFont(juce::Font(14.0f, juce::Font::bold));
    addAndMakeVisible(nameLabel);

    // Track buttons.
    addAndMakeVisible(muteButton);
    addAndMakeVisible(soloButton);
    addAndMakeVisible(recordButton);

    muteButton.onClick = [this]()
    {
        setMuted(!muted);

        if (onMuteChanged)
            onMuteChanged(muted);
    };

    soloButton.onClick = [this]()
    {
        setSolo(!solo);

        if (onSoloChanged)
            onSoloChanged(solo);
    };

    recordButton.onClick = [this]()
    {
        setRecordArmed(!recordArmed);

        if (onRecordArmChanged)
            onRecordArmChanged(recordArmed);
    };

    // Volume slider.
    volumeSlider.setSliderStyle(
        juce::Slider::LinearHorizontal
    );

    volumeSlider.setRange(0.0, 1.5, 0.01);
    volumeSlider.setValue(1.0);
    volumeSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight,
        false,
        45,
        18
    );

    volumeSlider.setTextValueSuffix("x");
    volumeSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colours::white
    );

    addAndMakeVisible(volumeSlider);

    volumeSlider.onValueChange = [this]()
    {
        trackVolume =
            static_cast<float>(volumeSlider.getValue());

        if (onVolumeChanged)
            onVolumeChanged(trackVolume);
    };

    // Pan slider.
    panSlider.setSliderStyle(
        juce::Slider::LinearHorizontal
    );

    panSlider.setRange(-1.0, 1.0, 0.01);
    panSlider.setValue(0.0);
    panSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight,
        false,
        45,
        18
    );

    panSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colours::white
    );

    addAndMakeVisible(panSlider);

    panSlider.onValueChange = [this]()
    {
        trackPan =
            static_cast<float>(panSlider.getValue());

        if (onPanChanged)
            onPanChanged(trackPan);
    };

    // Waveform display.
    addAndMakeVisible(waveformDisplay);

    waveformDisplay.setWaveformColour(trackColour);
    waveformDisplay.setBackgroundColour(
        juce::Colour::fromRGB(24, 27, 33)
    );

    updateControlAppearance();
}

WaveformTrack::~WaveformTrack() = default;

// Track name.

void WaveformTrack::setTrackName(const juce::String& name)
{
    trackName = name;

    nameLabel.setText(
        trackName,
        juce::dontSendNotification
    );

    repaint();
}

juce::String WaveformTrack::getTrackName() const
{
    return trackName;
}

// Track type.

void WaveformTrack::setTrackType(TrackType type)
{
    trackType = type;
    repaint();
}

WaveformTrack::TrackType WaveformTrack::getTrackType() const
{
    return trackType;
}

// Mute.

void WaveformTrack::setMuted(bool shouldMute)
{
    muted = shouldMute;
    updateControlAppearance();
}

bool WaveformTrack::isMuted() const
{
    return muted;
}

// Solo.

void WaveformTrack::setSolo(bool shouldSolo)
{
    solo = shouldSolo;
    updateControlAppearance();
}

bool WaveformTrack::isSolo() const
{
    return solo;
}

// Record arm.

void WaveformTrack::setRecordArmed(bool shouldArm)
{
    recordArmed = shouldArm;
    updateControlAppearance();
}

bool WaveformTrack::isRecordArmed() const
{
    return recordArmed;
}

// Volume.

void WaveformTrack::setTrackVolume(float volume)
{
    trackVolume = juce::jlimit(
        0.0f,
        1.5f,
        volume
    );

    volumeSlider.setValue(
        trackVolume,
        juce::dontSendNotification
    );
}

float WaveformTrack::getTrackVolume() const
{
    return trackVolume;
}

// Pan.

void WaveformTrack::setTrackPan(float pan)
{
    trackPan = juce::jlimit(
        -1.0f,
        1.0f,
        pan
    );

    panSlider.setValue(
        trackPan,
        juce::dontSendNotification
    );
}

float WaveformTrack::getTrackPan() const
{
    return trackPan;
}

// Audio loading.

bool WaveformTrack::loadAudioFile(
    const juce::File& audioFile
)
{
    const bool loaded =
        waveformDisplay.loadAudioFile(audioFile);

    if (loaded)
        repaint();

    return loaded;
}

void WaveformTrack::clearAudio()
{
    waveformDisplay.clearWaveform();
}

WaveformDisplay& WaveformTrack::getWaveformDisplay()
{
    return waveformDisplay;
}

// Track appearance.

void WaveformTrack::setTrackColour(juce::Colour colour)
{
    trackColour = colour;

    waveformDisplay.setWaveformColour(trackColour);

    repaint();
}

void WaveformTrack::setTrackHeight(int height)
{
    trackHeight = juce::jlimit(
        55,
        400,
        height
    );

    setSize(getWidth(), trackHeight);
}

int WaveformTrack::getTrackHeight() const
{
    return trackHeight;
}

// Drawing.

void WaveformTrack::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    g.fillAll(
        juce::Colour::fromRGB(32, 35, 42)
    );

    // Track color indicator.
    g.setColour(trackColour);

    g.fillRect(
        0,
        0,
        5,
        getHeight()
    );

    // Track separator.
    g.setColour(
        juce::Colour::fromRGB(65, 70, 80)
    );

    g.drawLine(
        0.0f,
        static_cast<float>(getHeight() - 1),
        static_cast<float>(getWidth()),
        static_cast<float>(getHeight() - 1),
        1.0f
    );

    // Track type label.
    juce::String typeName;

    switch (trackType)
    {
        case TrackType::Audio:
            typeName = "AUDIO";
            break;

        case TrackType::MIDI:
            typeName = "MIDI";
            break;

        case TrackType::Instrument:
            typeName = "INSTRUMENT";
            break;
    }

    g.setColour(
        juce::Colours::lightgrey.withAlpha(0.65f)
    );

    g.setFont(9.0f);

    g.drawText(
        typeName,
        12,
        getHeight() - 17,
        115,
        12,
        juce::Justification::centredLeft
    );
}

// Layout.

void WaveformTrack::resized()
{
    auto bounds = getLocalBounds().reduced(8, 5);

    auto controlArea = bounds.removeFromLeft(220);

    auto nameArea = controlArea.removeFromTop(24);

    nameLabel.setBounds(
        nameArea.removeFromLeft(125)
    );

    auto buttonArea = controlArea.removeFromTop(27);

    muteButton.setBounds(
        buttonArea.removeFromLeft(35)
    );

    buttonArea.removeFromLeft(4);

    soloButton.setBounds(
        buttonArea.removeFromLeft(35)
    );

    buttonArea.removeFromLeft(4);

    recordButton.setBounds(
        buttonArea.removeFromLeft(35)
    );

    auto volumeArea = controlArea.removeFromTop(25);

    volumeSlider.setBounds(volumeArea);

    auto panArea = controlArea.removeFromTop(25);

    panSlider.setBounds(panArea);

    bounds.removeFromLeft(8);

    waveformDisplay.setBounds(bounds);
}

// Control appearance.

void WaveformTrack::updateControlAppearance()
{
    muteButton.setColour(
        juce::TextButton::buttonColourId,
        muted
            ? juce::Colours::orange
            : juce::Colour::fromRGB(65, 70, 80)
    );

    soloButton.setColour(
        juce::TextButton::buttonColourId,
        solo
            ? juce::Colours::yellow
            : juce::Colour::fromRGB(65, 70, 80)
    );

    recordButton.setColour(
        juce::TextButton::buttonColourId,
        recordArmed
            ? juce::Colours::red
            : juce::Colour::fromRGB(65, 70, 80)
    );

    repaint();
}
