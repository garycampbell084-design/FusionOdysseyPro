#include "MeteringEngine.h"

#include <cmath>

MeteringEngine::MeteringEngine()
{
    for (auto& value : peakDb)
        value.store(-100.0f);

    for (auto& value : rmsDb)
        value.store(-100.0f);
}

MeteringEngine::~MeteringEngine() = default;

bool MeteringEngine::prepare(
    double sampleRate, int maximumExpectedBlockSize, int channels)
{
    if (sampleRate <= 0.0 || maximumExpectedBlockSize <= 0 ||
        channels < 1 || channels > maximumChannels)
        return false;

    currentSampleRate = sampleRate;
    maximumBlockSize = maximumExpectedBlockSize;
    channelCount = channels;

    computeKWeighting(sampleRate);
    reset();
    return true;
}

void MeteringEngine::reset()
{
    for (auto& channelFilters : kFilters)
        for (auto& filter : channelFilters)
            filter.resetState();

    peakHold.fill(0.0f);
    rmsMeanSquare.fill(0.0f);

    weightedWindowSquare = 0.0;
    weightedTotalSquare = 0.0;
    weightedTotalSamples = 0.0;
    analysedSamples = 0.0;

    for (auto& value : peakDb)
        value.store(-100.0f);

    for (auto& value : rmsDb)
        value.store(-100.0f);

    momentaryLufs.store(-100.0f);
    integratedLufs.store(-100.0f);
}

void MeteringEngine::computeKWeighting(double sampleRate)
{
    // Stage 1: high shelf, BS.1770 corner 1681.97 Hz, +3.9998 dB.
    // RBJ high-shelf with shelf slope S = 1.
    {
        const double frequency = 1681.974450955533;
        const double gainDb = 3.999843853973347;
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi *
                          frequency / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / 2.0 *
            std::sqrt(std::log(2.0) / 2.0 * 2.0);
        const double sqrtA = std::sqrt(A);

        const double b0 =      A * ((A + 1.0) + (A - 1.0) * cosW0 +
                                    2.0 * sqrtA * alpha);
        const double b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
        const double b2 =      A * ((A + 1.0) + (A - 1.0) * cosW0 -
                                    2.0 * sqrtA * alpha);
        const double a0 =          (A + 1.0) - (A - 1.0) * cosW0 +
                                    2.0 * sqrtA * alpha;
        const double a1 =    2.0 * ((A - 1.0) - (A + 1.0) * cosW0);
        const double a2 =          (A + 1.0) - (A - 1.0) * cosW0 -
                                    2.0 * sqrtA * alpha;

        for (auto& channelFilters : kFilters)
        {
            auto& filter = channelFilters[0];
            filter.b0 = static_cast<float>(b0 / a0);
            filter.b1 = static_cast<float>(b1 / a0);
            filter.b2 = static_cast<float>(b2 / a0);
            filter.a1 = static_cast<float>(a1 / a0);
            filter.a2 = static_cast<float>(a2 / a0);
        }
    }

    // Stage 2: high pass, BS.1770 corner 38.135 Hz, Q 0.5003.
    // RBJ high-pass.
    {
        const double frequency = 38.13547087602444;
        const double Q = 0.5003270373238773;
        const double w0 = 2.0 * juce::MathConstants<double>::pi *
                          frequency / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * Q);

        const double b0 =  (1.0 + cosW0) / 2.0;
        const double b1 = -(1.0 + cosW0);
        const double b2 =  (1.0 + cosW0) / 2.0;
        const double a0 =   1.0 + alpha;
        const double a1 =  -2.0 * cosW0;
        const double a2 =   1.0 - alpha;

        for (auto& channelFilters : kFilters)
        {
            auto& filter = channelFilters[1];
            filter.b0 = static_cast<float>(b0 / a0);
            filter.b1 = static_cast<float>(b1 / a0);
            filter.b2 = static_cast<float>(b2 / a0);
            filter.a1 = static_cast<float>(a1 / a0);
            filter.a2 = static_cast<float>(a2 / a0);
        }
    }
}

void MeteringEngine::processBlock(
    const juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin(
        buffer.getNumChannels(), channelCount);

    if (channels <= 0 || numSamples <= 0)
        return;

    // Window coefficients: 300 ms for channel RMS, 400 ms for
    // the momentary loudness window.
    const float rmsCoeff = static_cast<float>(
        1.0 - std::exp(-1.0 / (0.300 * currentSampleRate)));

    const double windowCoeff =
        1.0 - std::exp(-1.0 / (0.400 * currentSampleRate));

    // Peak ballistics: falls at roughly 20 dB per second.
    const float peakDecayPerSample = static_cast<float>(
        std::pow(10.0, -20.0 / (20.0 * currentSampleRate)));

    for (int i = 0; i < numSamples; ++i)
    {
        double weightedSum = 0.0;

        for (int ch = 0; ch < channels; ++ch)
        {
            const float sample = buffer.getSample(ch, i);
            const float magnitude = std::abs(sample);

            peakHold[ch] = juce::jmax(
                magnitude, peakHold[ch] * peakDecayPerSample);

            rmsMeanSquare[ch] += rmsCoeff *
                (sample * sample - rmsMeanSquare[ch]);

            float weighted = kFilters[ch][0].processSample(sample);
            weighted = kFilters[ch][1].processSample(weighted);

            weightedSum += static_cast<double>(weighted) * weighted;
        }

        weightedWindowSquare += windowCoeff *
            (weightedSum - weightedWindowSquare);

        weightedTotalSquare += weightedSum;
        weightedTotalSamples += 1.0;
        analysedSamples += 1.0;
    }

    for (int ch = 0; ch < channels; ++ch)
    {
        peakDb[ch].store(juce::Decibels::gainToDecibels(
            peakHold[ch], -100.0f));

        rmsDb[ch].store(juce::Decibels::gainToDecibels(
            std::sqrt(rmsMeanSquare[ch]), -100.0f));
    }

    if (weightedWindowSquare > 0.0)
    {
        momentaryLufs.store(static_cast<float>(
            -0.691 + 10.0 * std::log10(weightedWindowSquare)));
    }

    if (weightedTotalSamples > 0.0 &&
        weightedTotalSquare > 0.0)
    {
        integratedLufs.store(static_cast<float>(
            -0.691 + 10.0 * std::log10(
                weightedTotalSquare / weightedTotalSamples)));
    }
}

float MeteringEngine::getPeakDb(int channel) const
{
    if (channel < 0 || channel >= maximumChannels)
        return -100.0f;

    return peakDb[channel].load();
}

float MeteringEngine::getRmsDb(int channel) const
{
    if (channel < 0 || channel >= maximumChannels)
        return -100.0f;

    return rmsDb[channel].load();
}

float MeteringEngine::getMomentaryLufs() const
{
    return momentaryLufs.load();
}

float MeteringEngine::getIntegratedLufs() const
{
    return integratedLufs.load();
}

double MeteringEngine::getAnalysedSeconds() const
{
    return analysedSamples / currentSampleRate;
}
