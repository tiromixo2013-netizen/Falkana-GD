#include "Gd22SpawnTriggerPhaseAdapter.h"

#include <utility>

namespace falkana::gameplay {

bool Gd22SpawnTriggerPhaseAdapter::bind(
    core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
    InputProvider inputProvider, OutputConsumer outputConsumer) {
    if (!inputProvider || !outputConsumer)
        return false;
    inputProvider_ = std::move(inputProvider);
    outputConsumer_ = std::move(outputConsumer);
    callbacks[static_cast<std::size_t>(core::Gd22Phase::SpawnTriggers)] =
        [this](const core::Gd22PhaseContext& context) { update(context); };
    return true;
}

void Gd22SpawnTriggerPhaseAdapter::update(
    const core::Gd22PhaseContext& context) {
    lastStepValid_ = false;
    Gd22SpawnTriggerPhaseInput input;
    if (!inputProvider_(context, input))
        return;
    if (!gd22StepSpawnTriggerQueue(
            input.actions, static_cast<float>(context.physicsDelta),
            input.finishedIndices, result_))
        return;

    const Gd22SpawnTriggerPhaseOutput output{
        std::span<const std::size_t>(
            input.finishedIndices.data(), result_.finishedCount),
        result_.finishedCount
    };
    if (!outputConsumer_(context, output))
        return;
    lastStepValid_ = true;
}

} // namespace falkana::gameplay
