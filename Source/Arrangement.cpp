#include "Arrangement.h"

#include <algorithm>

Arrangement::Arrangement()
{
}

// Create audio region
juce::Uuid Arrangement::addAudioRegion(
    const juce::Uuid& trackID,
    const juce::String& name,
    const juce::File& audioFile,
    double startBeat,
    double lengthBeats)
{
    if (!audioFile.existsAsFile() ||
        startBeat < 0.0 ||
        lengthBeats <= 0.0)
    {
        return juce::Uuid::null();
    }

    ArrangementRegion region;

    region.id = juce::Uuid();
    region.trackID = trackID;
    region.name = name;
    region.type = RegionType::Audio;
    region.startBeat = startBeat;
    region.lengthBeats = lengthBeats;
    region.sourceFile = audioFile;

    const auto regionID = region.id;

    regions.push_back(std::move(region));

    return regionID;
}

// Create MIDI region
juce::Uuid Arrangement::addMidiRegion(
    const juce::Uuid& trackID,
    const juce::String& name,
    double startBeat,
    double lengthBeats)
{
    if (startBeat < 0.0 || lengthBeats <= 0.0)
        return juce::Uuid::null();

    ArrangementRegion region;

    region.id = juce::Uuid();
    region.trackID = trackID;
    region.name = name;
    region.type = RegionType::MIDI;
    region.startBeat = startBeat;
    region.lengthBeats = lengthBeats;

    const auto regionID = region.id;

    regions.push_back(std::move(region));

    return regionID;
}

// Remove region
bool Arrangement::removeRegion(
    const juce::Uuid& regionID)
{
    auto iterator = std::find_if(
        regions.begin(),
        regions.end(),
        [&regionID](const ArrangementRegion& region)
        {
            return region.id == regionID;
        }
    );

    if (iterator == regions.end())
        return false;

    regions.erase(iterator);

    return true;
}

// Find region
ArrangementRegion* Arrangement::getRegion(
    const juce::Uuid& regionID)
{
    for (auto& region : regions)
    {
        if (region.id == regionID)
            return &region;
    }

    return nullptr;
}

// Find region (read-only)
const ArrangementRegion* Arrangement::getRegion(
    const juce::Uuid& regionID) const
{
    for (const auto& region : regions)
    {
        if (region.id == regionID)
            return &region;
    }

    return nullptr;
}

// Get region by index
ArrangementRegion* Arrangement::getRegionAt(int index)
{
    if (index < 0 ||
        index >= static_cast<int>(regions.size()))
    {
        return nullptr;
    }

    return &regions[static_cast<size_t>(index)];
}

// Number of regions
int Arrangement::getNumRegions() const
{
    return static_cast<int>(regions.size());
}

// Move region along timeline
bool Arrangement::moveRegion(
    const juce::Uuid& regionID,
    double newStartBeat)
{
    auto* region = getRegion(regionID);

    if (region == nullptr || newStartBeat < 0.0)
        return false;

    region->startBeat = newStartBeat;

    return true;
}

// Resize region
bool Arrangement::resizeRegion(
    const juce::Uuid& regionID,
    double newLengthBeats)
{
    auto* region = getRegion(regionID);

    if (region == nullptr || newLengthBeats <= 0.0)
        return false;

    region->lengthBeats = newLengthBeats;

    return true;
}

// Mute region
bool Arrangement::setRegionMuted(
    const juce::Uuid& regionID,
    bool muted)
{
    auto* region = getRegion(regionID);

    if (region == nullptr)
        return false;

    region->muted = muted;

    return true;
}

// Set audio source offset
bool Arrangement::setAudioSourceOffset(
    const juce::Uuid& regionID,
    double offsetSeconds)
{
    auto* region = getRegion(regionID);

    if (region == nullptr ||
        region->type != RegionType::Audio ||
        offsetSeconds < 0.0)
    {
        return false;
    }

    region->sourceOffsetSeconds = offsetSeconds;

    return true;
}

// Set project tempo
void Arrangement::setTempo(double bpm)
{
    tempo = juce::jlimit(20.0, 300.0, bpm);
}

double Arrangement::getTempo() const
{
    return tempo;
}

// Set time signature
void Arrangement::setTimeSignature(
    int numerator,
    int denominator)
{
    const bool validDenominator =
        denominator == 1 ||
        denominator == 2 ||
        denominator == 4 ||
        denominator == 8 ||
        denominator == 16 ||
        denominator == 32;

    if (numerator < 1 ||
        numerator > 32 ||
        !validDenominator)
    {
        return;
    }

    timeSignatureNumerator = numerator;
    timeSignatureDenominator = denominator;
}

int Arrangement::getTimeSignatureNumerator() const
{
    return timeSignatureNumerator;
}

int Arrangement::getTimeSignatureDenominator() const
{
    return timeSignatureDenominator;
}

// Clear arrangement
void Arrangement::clearArrangement()
{
    regions.clear();
}

// Return all regions
const std::vector<ArrangementRegion>&
Arrangement::getRegions() const
{
    return regions;
}
