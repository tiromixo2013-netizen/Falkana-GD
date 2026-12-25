#include "falkana/gameplay/simulation_tick_scheduler.hpp"

#include <algorithm>
#include <cmath>

namespace falkana::gameplay {

SimulationTickScheduler::SimulationTickScheduler(SimulationTickConfig config) noexcept {
    if (!setConfig(config)) config_ = SimulationTickConfig{};
}

bool SimulationTickScheduler::setConfig(SimulationTickConfig config) noexcept {
    if (config.targetTicksPerSecond == 0 || config.maxCatchUpTicks == 0 ||
        !std::isfinite(config.maxFrameDeltaSeconds) ||
        config.maxFrameDeltaSeconds <= 0.0) return false;
    config_ = config;
    const double maxAccumulator =
        static_cast<double>(config_.maxCatchUpTicks) /
        static_cast<double>(config_.targetTicksPerSecond);
    accumulatorSeconds_ = std::min(accumulatorSeconds_, maxAccumulator);
    return true;
}

SimulationTickPlan SimulationTickScheduler::advance(double frameDeltaSeconds) noexcept {
    SimulationTickPlan result;
    if (!std::isfinite(frameDeltaSeconds) || frameDeltaSeconds < 0.0 ||
        config_.targetTicksPerSecond == 0 || config_.maxCatchUpTicks == 0)
        return result;

    const double tick = 1.0 / static_cast<double>(config_.targetTicksPerSecond);
    const double accepted = std::min(frameDeltaSeconds, config_.maxFrameDeltaSeconds);
    result.acceptedFrameDeltaSeconds = accepted;
    result.droppedTimeSeconds = frameDeltaSeconds - accepted;

    accumulatorSeconds_ += accepted;
    const double available = std::floor((accumulatorSeconds_ + tick * 1.0e-9) / tick);
    const auto due = available > 0.0 ? static_cast<std::size_t>(available) : 0U;
    result.tickCount = std::min(due, config_.maxCatchUpTicks);
    accumulatorSeconds_ -= static_cast<double>(result.tickCount) * tick;

    // Bound backlog after a hitch; report discarded time instead of silently spiraling.
    const double maxRemainder = tick * static_cast<double>(config_.maxCatchUpTicks);
    if (accumulatorSeconds_ > maxRemainder) {
        const double discarded = accumulatorSeconds_ - maxRemainder;
        accumulatorSeconds_ = maxRemainder;
        result.droppedTimeSeconds += discarded;
    }

    result.tickDeltaSeconds = tick;
    result.interpolationAlpha = std::clamp(accumulatorSeconds_ / tick, 0.0, 1.0);
    result.valid = true;
    return result;
}

} // namespace falkana::gameplay
