#pragma once

#include <cstddef>
#include <functional>

namespace falkana::core {

struct SimulationStepResult {
    std::size_t steps{0};
    double interpolation{0.0};
    double droppedSeconds{0.0};
};

// Deterministic fixed-step scheduler. The game chooses its tick rate explicitly;
// this class does not assume that render FPS equals simulation frequency.
class SimulationClock final {
public:
    explicit SimulationClock(double tickRateHz, std::size_t maxCatchUpSteps = 8);

    SimulationStepResult advance(double frameDeltaSeconds,
                                 const std::function<void(double)>& update);

    void reset() noexcept;
    double stepSeconds() const noexcept { return stepSeconds_; }

private:
    double stepSeconds_;
    double accumulator_{0.0};
    std::size_t maxCatchUpSteps_;
};

} // namespace falkana::core
