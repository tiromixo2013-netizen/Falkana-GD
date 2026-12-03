#include "Gd22SimulationPipeline.h"

#include <cmath>
#include <stdexcept>

namespace falkana::core {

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

} // namespace falkana::core
