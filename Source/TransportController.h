#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <functional>

class TransportController : public juce::Timer
{
public:
    enum class State
    {
        Stopped,
        Playing,
        Recording,
        Paused
    };

    TransportController();
    ~TransportController() override;

    void play();
    void stop();
    void pause();
    void startRecording();

    void setTempo(double bpm);
    double getTempo() const;

    void setTimeSignature(int numerator, int denominator);

    void setPositionInSeconds(double seconds);
    double getPositionInSeconds() const;

    // Core Integration (item B): the transport is the single
    // position authority. When a TransportController is bound to
    // AudioEngine, the engine enables engine clock drive: the
    // audio callback advances the position sample-accurately via
    // advanceBySamples() and the wall-clock timer stops moving
    // the position (it would otherwise double-advance it and
    // drift against the audio clock). A standalone transport
    // (e.g. FusionMainInterface's) keeps timer drive.
    void setEngineClockDrive(bool enabled);
    bool isEngineClockDriven() const;

    // Advances the position by numSamples / sampleRate with the
    // same loop wrap and project-end clamp as the timer path.
    // Safe to call from the audio thread: it only moves the
    // atomic position and never fires the std::function
    // callbacks (those stay on the message thread via the
    // timer). At the project end the position clamps and stays;
    // stopping is a message-thread decision.
    void advanceBySamples(int numSamples, double sampleRate);

    void setLoopEnabled(bool enabled);
    bool isLoopEnabled() const;

    void setLoopRange(double startSeconds, double endSeconds);

    double getLoopStart() const;
    double getLoopEnd() const;

    void setProjectLength(double seconds);
    double getProjectLength() const;

    State getState() const;

    bool isPlaying() const;
    bool isRecording() const;
    bool isStopped() const;

    void setUpdateRate(int updatesPerSecond);

    std::function<void(State)> onStateChanged;
    std::function<void(double)> onPositionChanged;
    std::function<void()> onLoopReached;

    void timerCallback() override;

private:
    std::atomic<State> currentState { State::Stopped };

    std::atomic<double> positionSeconds { 0.0 };
    std::atomic<double> tempo { 120.0 };

    std::atomic<double> loopStart { 0.0 };
    std::atomic<double> loopEnd { 16.0 };

    std::atomic<double> projectLength { 300.0 };

    std::atomic<bool> loopEnabled { false };

    std::atomic<bool> engineClockDrive { false };

    int timeSignatureNumerator = 4;
    int timeSignatureDenominator = 4;

    juce::uint64 lastUpdateMilliseconds = 0;

    void changeState(State newState);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        TransportController
    )
};
