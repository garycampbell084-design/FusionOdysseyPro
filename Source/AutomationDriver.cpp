#include "AutomationDriver.h"

#include "ProfessionalMixer.h"

void AutomationDriver::setMixer(ProfessionalMixer* mixerToDrive)
{
    mixer.store(mixerToDrive);
}

AutomationDriver::BindResult AutomationDriver::bindLane(
    AutomationEngine& engine,
    const juce::String& laneId,
    int channel)
{
    // Only parameters that resolve to a real mixer channel
    // parameter can bind. PluginParameter and the effect
    // parameters have no binding target today (see header).
    AutomationEngine::Lane lane;

    if (!engine.getLane(laneId, lane))
        return BindResult::LaneNotFound;

    if (!lane.enabled)
        return BindResult::LaneDisabled;

    switch (lane.parameter)
    {
        case AutomationEngine::Parameter::Volume:
        case AutomationEngine::Parameter::Pan:
        case AutomationEngine::Parameter::Mute:
            break;

        default:
            return BindResult::UnsupportedParameter;
    }

    Binding binding;
    binding.channel = channel;
    binding.parameter = lane.parameter;
    binding.points = lane.points; // already sorted by the engine

    const juce::ScopedLock lock(editLock);

    auto updated =
        std::make_shared<BindingSnapshot>(*std::atomic_load(&snapshot));

    // Rebinding a channel+parameter replaces the old binding.
    updated->bindings.erase(
        std::remove_if(
            updated->bindings.begin(),
            updated->bindings.end(),
            [&binding](const Binding& existing)
            {
                return existing.channel == binding.channel &&
                       existing.parameter == binding.parameter;
            }),
        updated->bindings.end());

    updated->bindings.push_back(std::move(binding));

    std::atomic_store(
        &snapshot,
        std::shared_ptr<const BindingSnapshot>(std::move(updated)));

    return BindResult::Bound;
}

void AutomationDriver::clearBindings()
{
    const juce::ScopedLock lock(editLock);

    std::atomic_store(
        &snapshot,
        std::shared_ptr<const BindingSnapshot>(
            std::make_shared<const BindingSnapshot>()));
}

int AutomationDriver::getBindingCount() const
{
    return (int) std::atomic_load(&snapshot)->bindings.size();
}

float AutomationDriver::evaluate(
    const Binding& binding,
    double positionSeconds)
{
    const auto& points = binding.points;

    if (points.empty())
        return 0.0f;

    if (positionSeconds <= points.front().timeSeconds)
        return points.front().value;

    if (positionSeconds >= points.back().timeSeconds)
        return points.back().value;

    for (size_t i = 1; i < points.size(); ++i)
    {
        if (positionSeconds <= points[i].timeSeconds)
        {
            const auto& previous = points[i - 1];
            const auto& current = points[i];

            const double span = current.timeSeconds - previous.timeSeconds;

            if (span <= 0.0)
                return current.value;

            const double mix =
                (positionSeconds - previous.timeSeconds) / span;

            return (float) (previous.value +
                (current.value - previous.value) * mix);
        }
    }

    return points.back().value;
}

void AutomationDriver::applyAtTime(double positionSeconds)
{
    auto* targetMixer = mixer.load();

    if (targetMixer == nullptr)
        return;

    const auto current = std::atomic_load(&snapshot);

    for (const auto& binding : current->bindings)
    {
        const float value = evaluate(binding, positionSeconds);

        switch (binding.parameter)
        {
            case AutomationEngine::Parameter::Volume:
                targetMixer->setChannelVolume(
                    binding.channel, juce::jmax(0.0f, value));
                break;

            case AutomationEngine::Parameter::Pan:
                targetMixer->setChannelPan(
                    binding.channel,
                    juce::jlimit(-1.0f, 1.0f, value));
                break;

            case AutomationEngine::Parameter::Mute:
                targetMixer->setChannelMuted(
                    binding.channel, value >= 0.5f);
                break;

            default:
                break;
        }
    }
}
