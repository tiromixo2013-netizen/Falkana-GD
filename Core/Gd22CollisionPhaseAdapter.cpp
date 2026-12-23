#include "Gd22CollisionPhaseAdapter.h"

#include <utility>

namespace falkana::gameplay {

bool Gd22CollisionPhaseAdapter::bind(
    core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
    InputProvider inputProvider,
    OutputConsumer outputConsumer) {
    if (!inputProvider || !outputConsumer)
        return false;

    inputProvider_ = std::move(inputProvider);
    outputConsumer_ = std::move(outputConsumer);
    callbacks[static_cast<std::size_t>(core::Gd22Phase::CommandsAndCollisionReset)] =
        [this](const core::Gd22PhaseContext&) { resetStep(); };
    callbacks[static_cast<std::size_t>(core::Gd22Phase::CollisionChecksAndSpecialUpdates)] =
        [this](const core::Gd22PhaseContext& context) { processCollisions(context); };
    return true;
}

void Gd22CollisionPhaseAdapter::resetStep() {
    output_ = {};
    providerFailed_ = false;
}

void Gd22CollisionPhaseAdapter::processCollisions(
    const core::Gd22PhaseContext& context) {
    if (providerFailed_ || !inputProvider_ || !outputConsumer_)
        return;

    Gd22CollisionFrameInput input;
    if (!inputProvider_(context, input)) {
        providerFailed_ = true;
        return;
    }

    Gd22CollisionFrameOutput next;
    next.candidateResults.reserve(input.candidates.size());
    for (std::size_t i = 0; i < input.candidates.size(); ++i) {
        const auto result = Gd22CollisionCandidateFilter::evaluate(input.candidates[i]);
        next.candidateResults.push_back(result);
        switch (result.status) {
        case Gd22CollisionCandidateStatus::Accepted:
            next.acceptedCandidateIndices.push_back(i);
            break;
        case Gd22CollisionCandidateStatus::DeferredToSpecialObjectPass:
            next.deferredCandidateIndices.push_back(i);
            break;
        case Gd22CollisionCandidateStatus::Rejected:
        case Gd22CollisionCandidateStatus::IncompleteGeometry:
            break;
        }
    }

    const auto ordered = TriggerDispatcher::order(input.triggers);
    next.orderedTriggers.reserve(ordered.size());
    for (const auto& dispatch : ordered) {
        if (TriggerDispatcher::shouldDispatch(
                dispatch.candidate, activationRecords_))
            next.orderedTriggers.push_back(dispatch);
    }

    if (!outputConsumer_(context, next)) {
        providerFailed_ = true;
        return;
    }

    // Commit one-shot activation only after the BaseGameLayer consumer
    // confirms that this ordered dispatch batch was accepted.
    for (const auto& dispatch : next.orderedTriggers) {
        if (dispatch.oneShotPerPlayer)
            TriggerDispatcher::markActivated(dispatch.candidate, activationRecords_);
    }
    output_ = std::move(next);
}

} // namespace falkana::gameplay
