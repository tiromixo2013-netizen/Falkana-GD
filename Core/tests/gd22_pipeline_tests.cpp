#include "Gd22SimulationPipeline.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

int main() {
    using falkana::core::Gd22Phase;
    using falkana::core::Gd22SimulationPipeline;
    using falkana::core::Gd22StepPlan;

    const Gd22StepPlan plan{2, 0.002, 0.12, 0.004};
    std::vector<Gd22Phase> executed;
    Gd22SimulationPipeline::PhaseCallbacks callbacks{};
    for (std::size_t i = 0; i < callbacks.size(); ++i) {
        callbacks[i] = [&, i](const auto& context) {
            if (context.phaseIndex != i ||
                context.phase != Gd22SimulationPipeline::order[i] ||
                context.stepCount != 2 ||
                std::abs(context.physicsDelta - 0.002) > 1e-12 ||
                std::abs(context.physicsSecond - 0.12) > 1e-12 ||
                std::abs(context.warpedPhysicsDelta - 0.004) > 1e-12) {
                executed.push_back(static_cast<Gd22Phase>(255));
                return;
            }
            executed.push_back(context.phase);
        };
    }

    Gd22SimulationPipeline::run(plan, callbacks);
    if (executed.size() != Gd22SimulationPipeline::phaseCount * 2) return 1;
    for (std::size_t step = 0; step < 2; ++step) {
        for (std::size_t phase = 0; phase < Gd22SimulationPipeline::phaseCount; ++phase) {
            if (executed[step * Gd22SimulationPipeline::phaseCount + phase] !=
                Gd22SimulationPipeline::order[phase]) return 2;
        }
    }

    callbacks[3] = {};
    executed.clear();
    Gd22SimulationPipeline::run(plan, callbacks);
    if (executed.size() != (Gd22SimulationPipeline::phaseCount - 1) * 2) return 3;
    for (const auto phase : executed) {
        if (phase == Gd22Phase::EffectsPreCollision) return 4;
    }

    if (Gd22SimulationPipeline::order.front() != Gd22Phase::SpawnTriggers ||
        Gd22SimulationPipeline::order.back() != Gd22Phase::Snapshots) return 5;

    const Gd22StepPlan invalid{0, 0.0, 0.0, 0.0};
    try {
        Gd22SimulationPipeline::run(invalid, callbacks);
        return 6;
    } catch (const std::invalid_argument&) {
    }
    return 0;
}
