#pragma once

#include <JuceHeader.h>
#include <vector>

enum class RegionType
{
    Audio,
    MIDI
};

struct ArrangementRegion
{
    juce::Uuid id;
    juce::Uuid trackID;

    juce::String name;
    RegionType type = RegionType::Audio;

    // Timeline position measured in musical beats.
    double startBeat = 0.0;
    double lengthBeats = 4.0;

    // Audio source information.
    juce::File sourceFile;
    double sourceOffsetSeconds = 0.0;

    bool muted = false;
};

class Arrangement
{
public:
    Arrangement();

    // Create regions.
    juce::Uuid addAudioRegion(
        const juce::Uuid& trackID,
        const juce::String& name,
        const juce::File& audioFile,
        double startBeat,
        double lengthBeats
    );

    juce::Uuid addMidiRegion(
        const juce::Uuid& trackID,
        const juce::String& name,
        double startBeat,
        double lengthBeats
    );

    // Remove and retrieve regions.
    bool removeRegion(const juce::Uuid& regionID);

    ArrangementRegion* getRegion(
        const juce::Uuid& regionID
    );

    const ArrangementRegion* getRegion(
        const juce::Uuid& regionID
    ) const;

    ArrangementRegion* getRegionAt(int index);

    int getNumRegions() const;

    // Edit regions.
    bool moveRegion(
        const juce::Uuid& regionID,
        double newStartBeat
    );

    bool resizeRegion(
        const juce::Uuid& regionID,
        double newLengthBeats
    );

    bool setRegionMuted(
        const juce::Uuid& regionID,
        bool muted
    );

    bool setAudioSourceOffset(
        const juce::Uuid& regionID,
        double offsetSeconds
    );

    // Arrangement controls.
    void setTempo(double bpm);

    double getTempo() const;

    void setTimeSignature(
        int numerator,
        int denominator
    );

    int getTimeSignatureNumerator() const;

    int getTimeSignatureDenominator() const;

    void clearArrangement();

    const std::vector<ArrangementRegion>& getRegions() const;

private:
    std::vector<ArrangementRegion> regions;

    double tempo = 120.0;

    int timeSignatureNumerator = 4;
    int timeSignatureDenominator = 4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Arrangement)
};
