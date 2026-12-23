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
    const auto resetPhase = static_cast<std::size_t>(
        core::Gd22Phase::CommandsAndCollisionReset);
    auto previousResetWork = std::move(callbacks[resetPhase]);
    callbacks[resetPhase] =
        [this, previousResetWork = std::move(previousResetWork)](
            const core::Gd22PhaseContext& context) {
            // Preserve the existing BaseGameLayer command-processing work.
            // The recovered 2.2081 order processes commands before resetting
            // per-step collision/ring bookkeeping.
            if (previousResetWork)
                previousResetWork(context);
            resetStep();
        };
    callbacks[static_cast<std::size_t>(core::Gd22Phase::CollisionChecksAndSpecialUpdates)] =
        [this](const core::Gd22PhaseContext& context) { processCollisions(context); };
    return true;
}

void Gd22CollisionPhaseAdapter::resetStep() {
    output_ = {};
    providerFailed_ = false;
    lastStepValid_ = true;
}

void Gd22CollisionPhaseAdapter::processCollisions(
    const core::Gd22PhaseContext& context) {
    lastStepValid_ = false;
    if (providerFailed_ || !inputProvider_ || !outputConsumer_)
        return;

    Gd22CollisionFrameInput input;
    if (!inputProvider_(context, input)) {
        providerFailed_ = true;
        return;
    }

    Gd22CollisionFrameOutput next;
    std::vector<std::size_t> objectIndices;
    std::vector<TriggerCandidate> localTriggers = input.triggers;
    if (input.spatialIndex) {
        if (!input.candidateAtObjectIndex ||
            !input.spatialIndex->queryCollisionCandidates(
                input.playerBounds, input.sweepDeltaX, input.broadPhasePadding,
                input.maxObjectReach, objectIndices)) {
            providerFailed_ = true;
            return;
        }
        next.candidateResults.reserve(objectIndices.size());
        next.evaluatedObjectIndices.reserve(objectIndices.size());
        for (const std::size_t objectIndex : objectIndices) {
            Gd22CollisionCandidateInput candidate;
            if (!input.candidateAtObjectIndex(objectIndex, candidate)) {
                providerFailed_ = true;
                return;
            }
            const auto result = Gd22CollisionCandidateFilter::evaluate(candidate);
            next.candidateResults.push_back(result);
            // In the original collisionCheckObjects() the object-type response
            // switch is reached only after the geometry and canTouchObject gates.
            // Do not decode/dispatch a trigger for rejected or deferred candidates.
            if (result.status == Gd22CollisionCandidateStatus::Accepted &&
                input.triggerAtObjectIndex) {
                std::optional<TriggerCandidate> trigger;
                if (!input.triggerAtObjectIndex(objectIndex, trigger)) {
                    providerFailed_ = true;
                    return;
                }
                if (trigger)
                    localTriggers.push_back(*trigger);
            }
            next.evaluatedObjectIndices.push_back(objectIndex);
            switch (result.status) {
            case Gd22CollisionCandidateStatus::Accepted:
                next.acceptedCandidateIndices.push_back(objectIndex);
                if (candidate.objectType == 0x19) {
                    next.slopeResponseCandidateIndices.push_back(objectIndex);
                    if (input.slopePreCollisionAtObjectIndex) {
                        Gd22SlopePreCollisionInput slopeInput;
                        if (!input.slopePreCollisionAtObjectIndex(objectIndex, slopeInput)) {
                            providerFailed_ = true;
                            return;
                        }
                        next.slopePreCollisionResults.push_back({
                            objectIndex, Gd22SlopePreCollision::evaluate(slopeInput)});
                    }
                }
                break;
            case Gd22CollisionCandidateStatus::DeferredToSpecialObjectPass:
                next.deferredCandidateIndices.push_back(objectIndex);
                break;
            case Gd22CollisionCandidateStatus::DeferredToSecondaryObjectPass:
                next.secondaryPassCandidateIndices.push_back(objectIndex);
                break;
            case Gd22CollisionCandidateStatus::Rejected:
            case Gd22CollisionCandidateStatus::IncompleteGeometry:
                break;
            }
        }
    } else {
        next.candidateResults.reserve(input.candidates.size());
        next.evaluatedObjectIndices.reserve(input.candidates.size());
        for (std::size_t i = 0; i < input.candidates.size(); ++i) {
            const auto result = Gd22CollisionCandidateFilter::evaluate(input.candidates[i]);
            next.candidateResults.push_back(result);
            next.evaluatedObjectIndices.push_back(i);
            switch (result.status) {
            case Gd22CollisionCandidateStatus::Accepted:
                next.acceptedCandidateIndices.push_back(i);
                if (input.candidates[i].objectType == 0x19) {
                    next.slopeResponseCandidateIndices.push_back(i);
                    if (input.slopePreCollisionAtObjectIndex) {
                        Gd22SlopePreCollisionInput slopeInput;
                        if (!input.slopePreCollisionAtObjectIndex(i, slopeInput)) {
                            providerFailed_ = true;
                            return;
                        }
                        next.slopePreCollisionResults.push_back({
                            i, Gd22SlopePreCollision::evaluate(slopeInput)});
                    }
                }
                break;
            case Gd22CollisionCandidateStatus::DeferredToSpecialObjectPass:
                next.deferredCandidateIndices.push_back(i);
                break;
            case Gd22CollisionCandidateStatus::DeferredToSecondaryObjectPass:
                next.secondaryPassCandidateIndices.push_back(i);
                break;
            case Gd22CollisionCandidateStatus::Rejected:
            case Gd22CollisionCandidateStatus::IncompleteGeometry:
                break;
            }
        }
    }

    const auto ordered = TriggerDispatcher::order(localTriggers);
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
    lastStepValid_ = true;
}

} // namespace falkana::gameplay
