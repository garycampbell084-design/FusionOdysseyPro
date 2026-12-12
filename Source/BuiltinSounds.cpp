#include "BuiltinSounds.h"

#include <cmath>

namespace
{
    using Buffer = juce::AudioBuffer<float>;

    float noiseSample(juce::Random& random)
    {
        return random.nextFloat() * 2.0f - 1.0f;
    }

    //==========================================================================
    // One-shot recipes. All mono at BuiltinSounds::kitSampleRate.

    Buffer makeKick()
    {
        const double sampleRate = BuiltinSounds::kitSampleRate;
        const int length = static_cast<int>(0.40 * sampleRate);
        Buffer buffer(1, length);
        buffer.clear();

        juce::Random random(101);
        double phase = 0.0;

        for (int i = 0; i < length; ++i)
        {
            const double t = i / sampleRate;

            // Pitch sweeps 155 Hz -> 45 Hz, fast at the start.
            const double frequency =
                45.0 + 110.0 * std::exp(-t * 28.0);

            phase += 2.0 * juce::MathConstants<double>::pi *
                     frequency / sampleRate;

            const double envelope = std::exp(-t * 7.0);
            float sample = static_cast<float>(
                std::sin(phase) * envelope * 0.95);

            // A little click in the first 3 ms for the beater.
            if (t < 0.003)
                sample += noiseSample(random) * 0.25f *
                          static_cast<float>(1.0 - t / 0.003);

            buffer.setSample(0, i, sample);
        }

        return buffer;
    }

    Buffer makeSnare()
    {
        const double sampleRate = BuiltinSounds::kitSampleRate;
        const int length = static_cast<int>(0.25 * sampleRate);
        Buffer buffer(1, length);
        buffer.clear();

        juce::Random random(202);
        double phase = 0.0;

        for (int i = 0; i < length; ++i)
        {
            const double t = i / sampleRate;

            phase += 2.0 * juce::MathConstants<double>::pi *
                     190.0 / sampleRate;

            const float noise = noiseSample(random) *
                static_cast<float>(std::exp(-t * 18.0)) * 0.65f;

            const float body = static_cast<float>(
                std::sin(phase) * std::exp(-t * 25.0)) * 0.5f;

            buffer.setSample(0, i, noise + body);
        }

        return buffer;
    }

    Buffer makeHat(bool open)
    {
        const double sampleRate = BuiltinSounds::kitSampleRate;
        const double duration = open ? 0.60 : 0.07;
        const double decay = open ? 7.0 : 60.0;
        const int length = static_cast<int>(duration * sampleRate);
        Buffer buffer(1, length);
        buffer.clear();

        juce::Random random(open ? 404 : 303);
        float lowpassState = 0.0f;

        for (int i = 0; i < length; ++i)
        {
            const double t = i / sampleRate;
            const float noise = noiseSample(random);

            // One-pole high-pass: output is what the low-pass
            // estimate of the noise leaves behind.
            lowpassState += 0.35f * (noise - lowpassState);
            const float highpassed = noise - lowpassState;

            buffer.setSample(
                0, i,
                highpassed * static_cast<float>(std::exp(-t * decay)) *
                    0.6f);
        }

        return buffer;
    }

    Buffer makeClap()
    {
        const double sampleRate = BuiltinSounds::kitSampleRate;
        const int length = static_cast<int>(0.35 * sampleRate);
        Buffer buffer(1, length);
        buffer.clear();

        juce::Random random(505);
        float lowpassState = 0.0f;

        for (int i = 0; i < length; ++i)
        {
            const double t = i / sampleRate;
            const float noise = noiseSample(random);

            // Band shape: gentle low-pass then subtract a slower
            // low-pass estimate (keeps the clap in the midrange).
            lowpassState += 0.55f * (noise - lowpassState);

            double envelope = 0.0;

            // Three fast bursts, then a decaying tail.
            for (double burstStart : { 0.0, 0.012, 0.025 })
            {
                if (t >= burstStart)
                    envelope += std::exp(-(t - burstStart) * 90.0);
            }

            if (t >= 0.025)
                envelope += 0.6 * std::exp(-(t - 0.025) * 12.0);

            buffer.setSample(
                0, i,
                lowpassState * static_cast<float>(envelope) * 0.45f);
        }

        return buffer;
    }

    Buffer makeBassNote()
    {
        const double sampleRate = BuiltinSounds::kitSampleRate;
        const int length = static_cast<int>(0.90 * sampleRate);
        Buffer buffer(1, length);
        buffer.clear();

        // A1 = MIDI 33 = 55 Hz.
        const double frequency = 55.0;

        for (int i = 0; i < length; ++i)
        {
            const double t = i / sampleRate;
            const double phase =
                2.0 * juce::MathConstants<double>::pi * frequency * t;

            const double attack =
                juce::jmin(1.0, t / 0.003);
            const double envelope = attack * std::exp(-t * 2.5);

            const float sample = static_cast<float>(
                (std::sin(phase) +
                 0.4 * std::sin(2.0 * phase) +
                 0.15 * std::sin(3.0 * phase)) *
                envelope * 0.55);

            buffer.setSample(0, i, sample);
        }

        return buffer;
    }

    Buffer makeKeysStab()
    {
        const double sampleRate = BuiltinSounds::kitSampleRate;
        const int length = static_cast<int>(0.80 * sampleRate);
        Buffer buffer(1, length);
        buffer.clear();

        // C major stab: C4 E4 G4 C5, root C4 = MIDI 60.
        const double frequencies[] =
            { 261.63, 329.63, 392.00, 523.25 };
        const float gains[] = { 0.30f, 0.24f, 0.24f, 0.15f };

        for (int i = 0; i < length; ++i)
        {
            const double t = i / sampleRate;
            const double attack = juce::jmin(1.0, t / 0.002);
            const double envelope = attack * std::exp(-t * 3.5);

            float sample = 0.0f;

            for (int note = 0; note < 4; ++note)
            {
                const double phase = std::fmod(
                    frequencies[note] * t, 1.0);

                // Triangle wave.
                sample += gains[note] * static_cast<float>(
                    phase < 0.5 ? 4.0 * phase - 1.0
                                : 3.0 - 4.0 * phase);
            }

            buffer.setSample(
                0, i, sample * static_cast<float>(envelope));
        }

        return buffer;
    }

    //==========================================================================
    bool writeWav(const juce::File& file, const Buffer& buffer,
                  juce::String& error)
    {
        file.deleteFile();

        juce::WavAudioFormat format;

        std::unique_ptr<juce::OutputStream> stream =
            file.createOutputStream();

        if (stream == nullptr)
        {
            error = "Could not create " + file.getFullPathName();
            return false;
        }

        auto options = juce::AudioFormatWriterOptions()
            .withSampleRate(BuiltinSounds::kitSampleRate)
            .withNumChannels(buffer.getNumChannels())
            .withBitsPerSample(16);

        auto writer = format.createWriterFor(stream, options);

        if (writer == nullptr)
        {
            error = "Could not write WAV " + file.getFullPathName();
            return false;
        }

        writer->writeFromAudioSampleBuffer(
            buffer, 0, buffer.getNumSamples());

        writer.reset();
        return true;
    }
}

//==============================================================================
BuiltinSounds::BuiltinSounds() = default;

juce::StringArray BuiltinSounds::getKitFileNames()
{
    return { "Kick.wav", "Snare.wav", "HatClosed.wav", "HatOpen.wav",
             "Clap.wav", "BassNote.wav", "KeysStab.wav" };
}

bool BuiltinSounds::generateKit(
    const juce::File& folder, juce::String& error)
{
    error.clear();
    lastError.clear();

    if (folder.createDirectory().failed())
    {
        error = "Could not create kit folder " +
                folder.getFullPathName();
        lastError = error;
        return false;
    }

    const std::pair<juce::String, Buffer> pieces[] = {
        { "Kick.wav",      makeKick() },
        { "Snare.wav",     makeSnare() },
        { "HatClosed.wav", makeHat(false) },
        { "HatOpen.wav",   makeHat(true) },
        { "Clap.wav",      makeClap() },
        { "BassNote.wav",  makeBassNote() },
        { "KeysStab.wav",  makeKeysStab() },
    };

    for (const auto& piece : pieces)
    {
        if (!writeWav(folder.getChildFile(piece.first),
                      piece.second, error))
        {
            lastError = error;
            return false;
        }
    }

    return true;
}

int BuiltinSounds::loadKitIntoSampler(
    SamplerEngine& sampler, const juce::File& folder)
{
    lastError.clear();

    // General MIDI drum map.
    const std::pair<juce::String, int> drumMap[] = {
        { "Kick.wav",      36 },
        { "Snare.wav",     38 },
        { "Clap.wav",      39 },
        { "HatClosed.wav", 42 },
        { "HatOpen.wav",   46 },
    };

    int loaded = 0;

    for (const auto& piece : drumMap)
    {
        if (sampler.loadSample(
                folder.getChildFile(piece.first), piece.second))
            ++loaded;
        else
            lastError = sampler.getLastError();
    }

    return loaded;
}

int BuiltinSounds::loadMelodicsIntoSampler(
    SamplerEngine& sampler, const juce::File& folder)
{
    lastError.clear();

    const std::pair<juce::String, int> melodicMap[] = {
        { "BassNote.wav", 33 },   // A1, the note it was tuned to
        { "KeysStab.wav", 60 },   // C4, root of the stab chord
    };

    int loaded = 0;

    for (const auto& piece : melodicMap)
    {
        if (sampler.loadSample(
                folder.getChildFile(piece.first), piece.second))
            ++loaded;
        else
            lastError = sampler.getLastError();
    }

    return loaded;
}

juce::String BuiltinSounds::getLastError() const
{
    return lastError;
}
