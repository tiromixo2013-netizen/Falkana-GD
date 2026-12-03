#include "SimulationClock.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace falkana::core {

SimulationClock::SimulationClock(double tickRateHz, std::size_t maxCatchUpSteps)
    : stepSeconds_(1.0 / tickRateHz), maxCatchUpSteps_(maxCatchUpSteps) {
    if (!std::isfinite(tickRateHz) || tickRateHz <= 0.0) {
        throw std::invalid_argument("tickRateHz must be finite and greater than zero");
    }
    if (maxCatchUpSteps_ == 0) {
        throw std::invalid_argument("maxCatchUpSteps must be greater than zero");
    }
}

SimulationStepResult SimulationClock::advance(
    double frameDeltaSeconds, const std::function<void(double)>& update) {
    if (!std::isfinite(frameDeltaSeconds) || frameDeltaSeconds < 0.0) {
        throw std::invalid_argument("frameDeltaSeconds must be finite and non-negative");
    }
    if (!update) {
        throw std::invalid_argument("update callback is required");
    }

    accumulator_ += frameDeltaSeconds;
    SimulationStepResult result{};

    while (accumulator_ >= stepSeconds_ && result.steps < maxCatchUpSteps_) {
        update(stepSeconds_);
        accumulator_ -= stepSeconds_;
        ++result.steps;
    }

    // Avoid an unbounded catch-up spiral after a long pause/background transition.
    // Dropped time is reported so the host can log it; it is never silently hidden.
    if (accumulator_ >= stepSeconds_) {
        const double retained = std::fmod(accumulator_, stepSeconds_);
        result.droppedSeconds = accumulator_ - retained;
        accumulator_ = retained;
    }

    result.interpolation = accumulator_ / stepSeconds_;
    return result;
}

void SimulationClock::reset() noexcept {
    accumulator_ = 0.0;
}

} // namespace falkana::core
