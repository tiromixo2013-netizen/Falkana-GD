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
    const bool hasOriginalBytes = !input.originalActionBytes.empty();
    if (hasOriginalBytes) {
        workingActions_.clear();
        workingActions_.reserve(input.originalActionBytes.size());
        for (const auto bytes : input.originalActionBytes) {
            Gd22SpawnTriggerActionState state{};
            if (!gd22081::abi::SpawnTriggerActionBytes::read(
                    std::span<const std::byte>(bytes.data(), bytes.size()), state))
                return;
            workingActions_.push_back(state);
        }
    } else {
        workingActions_.assign(input.actions.begin(), input.actions.end());
    }

    finishedIndices_.resize(workingActions_.size());
    if (!gd22StepSpawnTriggerQueue(
            workingActions_, static_cast<float>(context.physicsDelta),
            finishedIndices_, result_))
        return;

    const Gd22SpawnTriggerPhaseOutput output{
        workingActions_,
        std::span<const std::size_t>(
            finishedIndices_.data(), result_.finishedCount),
        result_.finishedCount
    };
    if (!outputConsumer_(context, output))
        return;

    // The consumer is the transaction's acceptance point. All raw spans were
    // validated during decode, so commit only the exact two scalar fields now.
    if (hasOriginalBytes) {
        for (std::size_t i = 0; i < input.originalActionBytes.size(); ++i) {
            if (!gd22081::abi::SpawnTriggerActionBytes::writeStepState(
                    input.originalActionBytes[i], workingActions_[i]))
                return;
        }
    }
    lastStepValid_ = true;
}

} // namespace falkana::gameplay
