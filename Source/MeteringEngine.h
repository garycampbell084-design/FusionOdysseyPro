#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

//==============================================================================
// FusionDAW - MeteringEngine (Step 34)
//
// Analysis-only metering: feed it every processed block and it
// tracks, per channel, peak and windowed RMS levels, plus a
// loudness foundation built on K-weighted mean squares:
//
//   - momentary loudness: 400 ms window, K-weighted, channels
//     summed with weight 1.0 (L/R), -0.691 offset - the
//     ITU-R BS.1770 formula shape
//   - integrated loudness: same weighting over everything since
//     reset - UNGATED. Real BS.1770 integrated loudness applies
//     absolute and relative gating; that gating pass is the
//     documented next step, so treat this number as a foundation,
//     not a broadcast-delivery measurement.
//
// The K-weighting is the standard two-stage filter (high shelf
// + high pass) computed from the BS.1770 corner frequencies with
// RBJ biquads, run as hand-rolled DF2T biquads per channel.
//
// Levels are published through atomics, so the UI can poll them
// from another thread. processBlock never modifies the audio.
//==============================================================================

class MeteringEngine
{
public:
    MeteringEngine();
    ~MeteringEngine();

    bool prepare(double sampleRate, int maximumBlockSize,
                 int channels = 2);

    void reset();

    void processBlock(const juce::AudioBuffer<float>& buffer);

    // Per-channel levels in dB (silence reads -100 dB).
    float getPeakDb(int channel) const;
    float getRmsDb(int channel) const;

    // Loudness in LUFS. Returns -100 until enough audio has
    // been analysed for the figure to mean anything.
    float getMomentaryLufs() const;
    float getIntegratedLufs() const;

    double getAnalysedSeconds() const;

private:
    struct Biquad
    {
        // Coefficients (a0 normalised to 1).
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;

        // DF2T state.
        float s1 = 0.0f, s2 = 0.0f;

        float processSample(float sample)
        {
            const float output =
                b0 * sample + s1;
            s1 = b1 * sample - a1 * output + s2;
            s2 = b2 * sample - a2 * output;
            return output;
        }

        void resetState()
        {
            s1 = 0.0f;
            s2 = 0.0f;
        }
    };

    void computeKWeighting(double sampleRate);

    static constexpr int maximumChannels = 2;

    // Per channel: [0] = high shelf stage, [1] = high pass stage.
    std::array<std::array<Biquad, 2>, maximumChannels> kFilters;

    std::array<std::atomic<float>, maximumChannels> peakDb;
    std::array<std::atomic<float>, maximumChannels> rmsDb;
    std::atomic<float> momentaryLufs { -100.0f };
    std::atomic<float> integratedLufs { -100.0f };

    std::array<float, maximumChannels> peakHold {};
    std::array<float, maximumChannels> rmsMeanSquare {};

    double weightedWindowSquare = 0.0;   // 400 ms momentary
    double weightedTotalSquare = 0.0;    // integrated
    double weightedTotalSamples = 0.0;
    double analysedSamples = 0.0;

    double currentSampleRate = 44100.0;
    int maximumBlockSize = 512;
    int channelCount = 2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeteringEngine)
};
