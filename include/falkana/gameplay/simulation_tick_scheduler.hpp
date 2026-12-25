#pragma once

#include <cstddef>
#include <cstdint>

namespace falkana::gameplay {

// Explicit fixed-tick scheduler for experiments with TPS Bypass.
// It does not alter the recovered legacy substep planner unless the host opts in.
struct SimulationTickConfig {
    std::uint32_t targetTicksPerSecond{240};
    std::size_t maxCatchUpTicks{8};
    double maxFrameDeltaSeconds{0.25};
};

struct SimulationTickPlan {
    std::size_t tickCount{};
    double tickDeltaSeconds{};
    double interpolationAlpha{};
    double acceptedFrameDeltaSeconds{};
    double droppedTimeSeconds{};
    bool valid{};
};

class SimulationTickScheduler {
public:
    explicit SimulationTickScheduler(SimulationTickConfig config = {}) noexcept;
    bool setConfig(SimulationTickConfig config) noexcept;
    const SimulationTickConfig& config() const noexcept { return config_; }
    void reset() noexcept { accumulatorSeconds_ = 0.0; }
    SimulationTickPlan advance(double frameDeltaSeconds) noexcept;
    double accumulatedSeconds() const noexcept { return accumulatorSeconds_; }

private:
    SimulationTickConfig config_{};
    double accumulatorSeconds_{};
};

} // namespace falkana::gameplay
