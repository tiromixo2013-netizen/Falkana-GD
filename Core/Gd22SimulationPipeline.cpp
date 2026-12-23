#include "Gd22SimulationPipeline.h"

#include <cmath>
#include <stdexcept>

namespace falkana::core {

bool Gd22SimulationPipeline::hasAllCallbacks(const PhaseCallbacks& callbacks) noexcept {
    for (const auto& callback : callbacks) {
        if (!callback) return false;
    }
    return true;
}

void Gd22SimulationPipeline::runComplete(
    const Gd22StepPlan& plan,
    const PhaseCallbacks& callbacks) {
    if (!hasAllCallbacks(callbacks))
        throw std::logic_error("GD 2.2 simulation is incomplete: one or more phase callbacks are not wired");
    run(plan, callbacks);
}

void Gd22SimulationPipeline::run(
    const Gd22StepPlan& plan,
    const PhaseCallbacks& callbacks) {
    if (plan.stepCount < 1 ||
        !std::isfinite(plan.physicsDelta) || plan.physicsDelta < 0.0 ||
        !std::isfinite(plan.physicsSecond) || plan.physicsSecond < 0.0 ||
        !std::isfinite(plan.warpedPhysicsDelta) || plan.warpedPhysicsDelta < 0.0) {
        throw std::invalid_argument("Gd22SimulationPipeline requires a valid step plan");
    }

    for (int step = 0; step < plan.stepCount; ++step) {
        for (std::size_t phase = 0; phase < phaseCount; ++phase) {
            if (!callbacks[phase]) continue;
            const Gd22PhaseContext context{
                order[phase],
                phase,
                step,
                plan.stepCount,
                plan.physicsDelta,
                plan.physicsSecond,
                plan.warpedPhysicsDelta
            };
            callbacks[phase](context);
        }
    }
}

Gd22RunResult Gd22SimulationPipeline::runCompleteAdaptive(
    double modifiedFrameDelta,
    double initialTimewarp,
    const std::function<double()>& currentTimewarp,
    const PhaseCallbacks& callbacks) {
    if (!hasAllCallbacks(callbacks))
        throw std::logic_error("GD 2.2 adaptive simulation is incomplete: one or more phase callbacks are not wired");
    return runAdaptive(modifiedFrameDelta, initialTimewarp, currentTimewarp, callbacks);
}

Gd22RunResult Gd22SimulationPipeline::runAdaptive(
    double modifiedFrameDelta,
    double initialTimewarp,
    const std::function<double()>& currentTimewarp,
    const PhaseCallbacks& callbacks) {
    if (!std::isfinite(modifiedFrameDelta) || modifiedFrameDelta < 0.0 ||
        !std::isfinite(initialTimewarp) || initialTimewarp <= 0.0 ||
        !currentTimewarp) {
        throw std::invalid_argument("Gd22SimulationPipeline::runAdaptive received invalid timing input");
    }

    Gd22RunResult result{};
    double remaining = modifiedFrameDelta;
    double activeTimewarp = initialTimewarp;
    std::size_t segmentIndex = 0;

    while (remaining > 0.0) {
        const Gd22StepPlan plan = Gd22StepPlan::make(remaining, activeTimewarp);
        ++result.segments;
        bool replanRemainder = false;

        for (int step = 0; step < plan.stepCount; ++step) {
            for (std::size_t phase = 0; phase < phaseCount; ++phase) {
                if (callbacks[phase]) {
                    const Gd22PhaseContext context{
                        order[phase],
                        phase,
                        step,
                        plan.stepCount,
                        plan.physicsDelta,
                        plan.physicsSecond,
                        plan.warpedPhysicsDelta,
                        segmentIndex
                    };
                    callbacks[phase](context);
                }

                // GDP checks for a changed timewarp after end checks/save-position
                // work, then still completes post-collision/state/camera phases.
                // Resolve the boundary by semantic phase, not a fragile array index:
                // phase ordering may grow as more verified source stages are ported.
                if (order[phase] == Gd22Phase::EndChecksAndSavePositions) {
                    const double nextTimewarp = currentTimewarp();
                    if (!std::isfinite(nextTimewarp) || nextTimewarp <= 0.0)
                        throw std::invalid_argument("timewarp callback returned an invalid value");

                    if (nextTimewarp != activeTimewarp && step + 1 < plan.stepCount) {
                        const double remainder = plan.physicsDelta *
                            static_cast<double>(plan.stepCount - step - 1);
                        result.reprocessedSeconds += remainder;
                        remaining = remainder;
                        activeTimewarp = nextTimewarp;
                        replanRemainder = true;
                    }
                }
            }

            ++result.physicsSteps;
            if (replanRemainder)
                break;
        }

        if (!replanRemainder)
            remaining = 0.0;
        ++segmentIndex;
    }

    return result;
}

} // namespace falkana::core
