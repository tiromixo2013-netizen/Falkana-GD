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
    for (std::size_t step = 0; step < 2; ++step)
        for (std::size_t phase = 0; phase < Gd22SimulationPipeline::phaseCount; ++phase)
            if (executed[step * Gd22SimulationPipeline::phaseCount + phase] !=
                Gd22SimulationPipeline::order[phase]) return 2;

    callbacks[3] = {};
    executed.clear();
    Gd22SimulationPipeline::run(plan, callbacks);
    if (executed.size() != (Gd22SimulationPipeline::phaseCount - 1) * 2) return 3;
    for (const auto phase : executed)
        if (phase == Gd22Phase::EffectsPreCollision) return 4;

    if (Gd22SimulationPipeline::order.front() != Gd22Phase::SpawnTriggers ||
        Gd22SimulationPipeline::order.back() != Gd22Phase::Snapshots) return 5;

    if (Gd22SimulationPipeline::hasAllCallbacks(callbacks)) return 13;
    try {
        Gd22SimulationPipeline::runComplete(plan, callbacks);
        return 15;
    } catch (const std::logic_error&) {}
    callbacks[3] = [&](const auto& context) { executed.push_back(context.phase); };
    if (!Gd22SimulationPipeline::hasAllCallbacks(callbacks)) return 16;
    executed.clear();
    Gd22SimulationPipeline::runComplete(plan, callbacks);
    if (executed.size() != Gd22SimulationPipeline::phaseCount * 2) return 17;

    const Gd22StepPlan invalid{0, 0.0, 0.0, 0.0};
    try {
        Gd22SimulationPipeline::run(invalid, callbacks);
        return 6;
    } catch (const std::invalid_argument&) {}

    double liveTimewarp = 1.0;
    std::vector<falkana::core::Gd22PhaseContext> adaptiveContexts;
    Gd22SimulationPipeline::PhaseCallbacks adaptiveCallbacks{};
    for (auto& callback : adaptiveCallbacks) {
        callback = [&](const auto& context) {
            adaptiveContexts.push_back(context);
            if (context.phase == Gd22Phase::EndChecksAndSavePositions &&
                context.segmentIndex == 0 && context.stepIndex == 0)
                liveTimewarp = 0.5;
        };
    }

    callbacks[3] = {};
    try {
        Gd22SimulationPipeline::runCompleteAdaptive(
            1.0 / 60.0, 1.0, [&]() { return liveTimewarp; }, callbacks);
        return 18;
    } catch (const std::logic_error&) {}
    callbacks[3] = [&](const auto& context) { executed.push_back(context.phase); };
    const auto adaptive = Gd22SimulationPipeline::runCompleteAdaptive(
        1.0 / 60.0, 1.0, [&]() { return liveTimewarp; }, adaptiveCallbacks);
    if (adaptive.segments != 2 || adaptive.physicsSteps != 7) return 7;
    if (std::abs(adaptive.reprocessedSeconds - 3.0 / 240.0) > 1e-10) return 8;
    if (adaptiveContexts.size() != Gd22SimulationPipeline::phaseCount * 7) return 9;
    if (adaptiveContexts[0].segmentIndex != 0 ||
        adaptiveContexts[Gd22SimulationPipeline::phaseCount].segmentIndex != 1) return 10;
    if (std::abs(adaptiveContexts[0].physicsDelta - 1.0 / 240.0) > 1e-10) return 11;
    if (std::abs(adaptiveContexts[Gd22SimulationPipeline::phaseCount].physicsDelta -
                 1.0 / 480.0) > 1e-10) return 12;

    // A timewarp change at phase 9 does not skip phases 10-14 of that step.
    for (std::size_t phase = 0; phase < Gd22SimulationPipeline::phaseCount; ++phase) {
        const auto& context = adaptiveContexts[phase];
        if (context.phaseIndex != phase || context.segmentIndex != 0) return 19;
    }
    for (std::size_t phase = 10; phase < Gd22SimulationPipeline::phaseCount; ++phase)
        if (adaptiveContexts[phase].phase != Gd22SimulationPipeline::order[phase]) return 20;

    return 0;
}
