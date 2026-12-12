#include "TransportController.h"

#include <cmath>

TransportController::TransportController()
{
    lastUpdateMilliseconds = juce::Time::getMillisecondCounter();
    startTimerHz(30);
}

TransportController::~TransportController()
{
    stopTimer();
}

void TransportController::play()
{
    changeState(State::Playing);
}

void TransportController::stop()
{
    changeState(State::Stopped);
    setPositionInSeconds(0.0);
}

void TransportController::pause()
{
    if (currentState.load() == State::Playing ||
        currentState.load() == State::Recording)
    {
        changeState(State::Paused);
    }
}

void TransportController::startRecording()
{
    changeState(State::Recording);
}

void TransportController::changeState(State newState)
{
    if (currentState.exchange(newState) != newState)
    {
        lastUpdateMilliseconds =
            juce::Time::getMillisecondCounter();

        if (onStateChanged)
            onStateChanged(newState);
    }
}

void TransportController::setTempo(double bpm)
{
    tempo.store(juce::jlimit(1.0, 999.0, bpm));
}

double TransportController::getTempo() const
{
    return tempo.load();
}

void TransportController::setTimeSignature(
    int numerator,
    int denominator)
{
    timeSignatureNumerator =
        juce::jlimit(1, 32, numerator);

    const int allowed[] = { 1, 2, 4, 8, 16, 32 };

    bool valid = false;

    for (int value : allowed)
    {
        if (value == denominator)
            valid = true;
    }

    timeSignatureDenominator =
        valid ? denominator : 4;
}

void TransportController::setPositionInSeconds(double seconds)
{
    const double safePosition =
        juce::jlimit(0.0, projectLength.load(), seconds);

    positionSeconds.store(safePosition);

    lastUpdateMilliseconds =
        juce::Time::getMillisecondCounter();

    if (onPositionChanged)
        onPositionChanged(safePosition);
}

double TransportController::getPositionInSeconds() const
{
    return positionSeconds.load();
}

void TransportController::setLoopEnabled(bool enabled)
{
    loopEnabled.store(enabled);
}

bool TransportController::isLoopEnabled() const
{
    return loopEnabled.load();
}

void TransportController::setLoopRange(
    double startSeconds,
    double endSeconds)
{
    startSeconds = juce::jmax(0.0, startSeconds);
    endSeconds = juce::jmax(startSeconds + 0.01, endSeconds);

    loopStart.store(startSeconds);
    loopEnd.store(endSeconds);
}

double TransportController::getLoopStart() const
{
    return loopStart.load();
}

double TransportController::getLoopEnd() const
{
    return loopEnd.load();
}

void TransportController::setProjectLength(double seconds)
{
    projectLength.store(juce::jmax(0.1, seconds));

    if (positionSeconds.load() > seconds)
        setPositionInSeconds(seconds);
}

double TransportController::getProjectLength() const
{
    return projectLength.load();
}

TransportController::State TransportController::getState() const
{
    return currentState.load();
}

bool TransportController::isPlaying() const
{
    return currentState.load() == State::Playing;
}

bool TransportController::isRecording() const
{
    return currentState.load() == State::Recording;
}

bool TransportController::isStopped() const
{
    return currentState.load() == State::Stopped;
}

void TransportController::setUpdateRate(int updatesPerSecond)
{
    startTimerHz(juce::jlimit(1, 120, updatesPerSecond));
}

void TransportController::setEngineClockDrive(bool enabled)
{
    engineClockDrive.store(enabled);

    // Keep the elapsed-time baseline fresh so that if drive is
    // handed back to the timer it does not jump by the whole
    // engine-driven span.
    lastUpdateMilliseconds =
        juce::Time::getMillisecondCounter();
}

bool TransportController::isEngineClockDriven() const
{
    return engineClockDrive.load();
}

void TransportController::advanceBySamples(
    int numSamples,
    double sampleRate)
{
    if (numSamples <= 0 || sampleRate <= 0.0)
        return;

    double newPosition =
        positionSeconds.load() +
        static_cast<double>(numSamples) / sampleRate;

    if (loopEnabled.load() &&
        newPosition >= loopEnd.load())
    {
        const double start = loopStart.load();
        const double end = loopEnd.load();
        const double length = end - start;

        if (length > 0.0)
        {
            newPosition = start +
                std::fmod(
                    newPosition - start,
                    length
                );
        }
    }

    if (newPosition >= projectLength.load())
        newPosition = projectLength.load();

    positionSeconds.store(newPosition);
}

void TransportController::timerCallback()
{
    const State state = currentState.load();

    if (state != State::Playing &&
        state != State::Recording)
    {
        lastUpdateMilliseconds =
            juce::Time::getMillisecondCounter();

        return;
    }

    // Core Integration: while the audio engine drives the clock,
    // the timer must not advance the position as well - the
    // engine's sample clock is the authority.
    if (engineClockDrive.load())
    {
        lastUpdateMilliseconds =
            juce::Time::getMillisecondCounter();

        return;
    }

    const juce::uint64 now =
        juce::Time::getMillisecondCounter();

    const double elapsedSeconds =
        static_cast<double>(now - lastUpdateMilliseconds)
        / 1000.0;

    lastUpdateMilliseconds = now;

    double newPosition =
        positionSeconds.load() + elapsedSeconds;

    if (loopEnabled.load() &&
        newPosition >= loopEnd.load())
    {
        const double start = loopStart.load();
        const double end = loopEnd.load();
        const double length = end - start;

        if (length > 0.0)
        {
            newPosition = start +
                std::fmod(
                    newPosition - start,
                    length
                );
        }

        if (onLoopReached)
            onLoopReached();
    }

    if (newPosition >= projectLength.load())
    {
        newPosition = projectLength.load();

        positionSeconds.store(newPosition);

        changeState(State::Stopped);

        if (onPositionChanged)
            onPositionChanged(newPosition);

        return;
    }

    positionSeconds.store(newPosition);

    if (onPositionChanged)
        onPositionChanged(newPosition);
}
