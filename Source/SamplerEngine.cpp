#include "SamplerEngine.h"
#include <cmath>
#include <algorithm>

SamplerEngine::SamplerEngine()
{
    formatManager.registerBasicFormats();
    voices.resize(maximumVoices);
}

SamplerEngine::~SamplerEngine()
{
    releaseResources();
}

void SamplerEngine::prepare(
    double sampleRate,
    int blockSize,
    int outputChannels)
{
    if (sampleRate <= 0.0 || blockSize <= 0 ||
        outputChannels <= 0)
        return;

    currentSampleRate = sampleRate;
    maximumBlockSize = blockSize;
    outputChannelCount = juce::jmin(2, outputChannels);
}

void SamplerEngine::releaseResources()
{
    for (auto& voice : voices)
        voice.active = false;
}

bool SamplerEngine::loadSample(
    const juce::File& file,
    int rootNote)
{
    if (!file.existsAsFile())
    {
        lastError = "Sample file does not exist.";
        return false;
    }

    rootNote = juce::jlimit(0, 127, rootNote);

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));

    if (reader == nullptr)
    {
        lastError = "Unsupported audio file format.";
        return false;
    }

    if (reader->lengthInSamples <= 0 ||
        reader->lengthInSamples > 100000000)
    {
        lastError = "Invalid or excessively large sample.";
        return false;
    }

    auto sample = std::make_shared<Sample>();

    const int channels = juce::jlimit(
        1, 2, static_cast<int>(reader->numChannels));

    const int length = static_cast<int>(
        reader->lengthInSamples);

    sample->audio.setSize(channels, length);

    if (!reader->read(
        &sample->audio,
        0,
        length,
        0,
        true,
        channels > 1))
    {
        lastError = "Could not read sample data.";
        return false;
    }

    sample->info.id = juce::Uuid().toString();
    sample->info.name = file.getFileNameWithoutExtension();
    sample->info.file = file;
    sample->info.sampleRate = reader->sampleRate;
    sample->info.durationSeconds =
        static_cast<double>(length) / reader->sampleRate;
    sample->info.rootNote = rootNote;

    const juce::ScopedLock lock(sampleLock);
    samples.push_back(sample);

    lastError.clear();
    return true;
}

bool SamplerEngine::removeSample(
    const juce::String& sampleId)
{
    const juce::ScopedLock lock(sampleLock);

    for (size_t i = 0; i < samples.size(); ++i)
    {
        if (samples[i]->info.id == sampleId)
        {
            for (auto& voice : voices)
            {
                if (voice.sampleIndex == static_cast<int>(i))
                    voice.active = false;
            }

            samples.erase(samples.begin() + i);

            for (auto& voice : voices)
            {
                if (voice.sampleIndex > static_cast<int>(i))
                    --voice.sampleIndex;
            }

            return true;
        }
    }

    return false;
}

void SamplerEngine::clearSamples()
{
    const juce::ScopedLock lock(sampleLock);

    for (auto& voice : voices)
        voice.active = false;

    samples.clear();
}

int SamplerEngine::findSampleForNote(int midiNote) const
{
    if (samples.empty())
        return -1;

    int bestIndex = -1;
    int smallestDistance = 1000;

    for (int i = 0; i < static_cast<int>(samples.size()); ++i)
    {
        const int distance = std::abs(
            samples[i]->info.rootNote - midiNote);

        if (distance < smallestDistance)
        {
            smallestDistance = distance;
            bestIndex = i;
        }
    }

    return bestIndex;
}

void SamplerEngine::startVoice(
    int midiNote,
    float velocity)
{
    const int sampleIndex = findSampleForNote(midiNote);

    if (sampleIndex < 0)
        return;

    int voiceIndex = -1;

    for (int i = 0; i < maximumVoices; ++i)
    {
        if (!voices[i].active)
        {
            voiceIndex = i;
            break;
        }
    }

    if (voiceIndex < 0)
        voiceIndex = 0;

    auto& voice = voices[voiceIndex];

    const auto& sample = *samples[sampleIndex];

    const double semitones =
        midiNote - sample.info.rootNote +
        pitchBend.load();

    voice.sampleIndex = sampleIndex;
    voice.midiNote = midiNote;
    voice.position = 0.0;

    voice.playbackRate =
        std::pow(2.0, semitones / 12.0) *
        sample.info.sampleRate / currentSampleRate;

    voice.velocity = juce::jlimit(0.0f, 1.0f, velocity);
    voice.active = true;
    voice.releasing = false;
    voice.releaseGain = 1.0f;
}

void SamplerEngine::stopVoice(int midiNote)
{
    for (auto& voice : voices)
    {
        if (voice.active && voice.midiNote == midiNote)
            voice.releasing = true;
    }
}

void SamplerEngine::noteOn(int midiNote, float velocity)
{
    startVoice(midiNote, velocity);
}

void SamplerEngine::noteOff(int midiNote)
{
    stopVoice(midiNote);
}

void SamplerEngine::processBlock(
    juce::AudioBuffer<float>& output,
    const juce::MidiBuffer& midi)
{
    output.clear();

    const juce::ScopedTryLock lock(sampleLock);

    if (!lock.isLocked())
        return;

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
            startVoice(
                message.getNoteNumber(),
                message.getFloatVelocity());

        else if (message.isNoteOff())
            stopVoice(message.getNoteNumber());

        else if (message.isAllNotesOff() ||
                 message.isAllSoundOff())
        {
            for (auto& voice : voices)
                voice.active = false;
        }
    }

    const int channels = juce::jmin(
        output.getNumChannels(), outputChannelCount);

    const int numSamples = output.getNumSamples();

    const float master = masterVolume.load();

    for (auto& voice : voices)
    {
        if (!voice.active ||
            voice.sampleIndex < 0 ||
            voice.sampleIndex >= static_cast<int>(samples.size()))
            continue;

        const auto& sample = *samples[voice.sampleIndex];

        const int sourceChannels =
            sample.audio.getNumChannels();

        const int sourceLength =
            sample.audio.getNumSamples();

        const float gain =
            master * voice.velocity * sample.info.volume;

        for (int i = 0; i < numSamples; ++i)
        {
            const int index = static_cast<int>(voice.position);

            if (index >= sourceLength)
            {
                if (sample.info.looping)
                    voice.position = 0.0;
                else
                {
                    voice.active = false;
                    break;
                }
            }

            const int safeIndex = static_cast<int>(
                voice.position);

            const int nextIndex = juce::jmin(
                safeIndex + 1, sourceLength - 1);

            const float fraction = static_cast<float>(
                voice.position - safeIndex);

            float left = sample.audio.getSample(
                0, safeIndex);

            float right = sourceChannels > 1
                ? sample.audio.getSample(1, safeIndex)
                : left;

            left += (sample.audio.getSample(
                0, nextIndex) - left) * fraction;

            if (sourceChannels > 1)
            {
                right += (sample.audio.getSample(
                    1, nextIndex) - right) * fraction;
            }
            else
            {
                right = left;
            }

            float release = 1.0f;

            if (voice.releasing)
            {
                voice.releaseGain *= 0.9995f;
                release = voice.releaseGain;

                if (voice.releaseGain < 0.001f)
                {
                    voice.active = false;
                    break;
                }
            }

            if (channels > 0)
                output.addSample(
                    0, i, left * gain * release);

            if (channels > 1)
                output.addSample(
                    1, i, right * gain * release);

            voice.position += voice.playbackRate;
        }
    }
}

bool SamplerEngine::setSampleVolume(
    const juce::String& sampleId,
    float volume)
{
    const juce::ScopedLock lock(sampleLock);

    for (auto& sample : samples)
    {
        if (sample->info.id == sampleId)
        {
            sample->info.volume =
                juce::jlimit(0.0f, 2.0f, volume);
            return true;
        }
    }

    return false;
}

bool SamplerEngine::setSampleRootNote(
    const juce::String& sampleId,
    int rootNote)
{
    const juce::ScopedLock lock(sampleLock);

    for (auto& sample : samples)
    {
        if (sample->info.id == sampleId)
        {
            sample->info.rootNote =
                juce::jlimit(0, 127, rootNote);
            return true;
        }
    }

    return false;
}

bool SamplerEngine::setSampleLooping(
    const juce::String& sampleId,
    bool looping)
{
    const juce::ScopedLock lock(sampleLock);

    for (auto& sample : samples)
    {
        if (sample->info.id == sampleId)
        {
            sample->info.looping = looping;
            return true;
        }
    }

    return false;
}

void SamplerEngine::setMasterVolume(float volume)
{
    masterVolume.store(juce::jlimit(0.0f, 2.0f, volume));
}

void SamplerEngine::setPitchBend(float semitones)
{
    pitchBend.store(juce::jlimit(-12.0f, 12.0f, semitones));
}

int SamplerEngine::getSampleCount() const
{
    const juce::ScopedLock lock(sampleLock);
    return static_cast<int>(samples.size());
}

std::vector<SamplerEngine::SampleInfo>
SamplerEngine::getSamples() const
{
    const juce::ScopedLock lock(sampleLock);

    std::vector<SampleInfo> result;

    for (const auto& sample : samples)
        result.push_back(sample->info);

    return result;
}

juce::String SamplerEngine::getLastError() const
{
    return lastError;
}
