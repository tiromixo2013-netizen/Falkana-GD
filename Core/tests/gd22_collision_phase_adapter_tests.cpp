#include "Gd22CollisionPhaseAdapter.h"
#include "GdLevelSpatialIndex.h"

#include <cassert>
#include <cstddef>
#include <vector>

using namespace falkana;
using namespace falkana::gameplay;

int main() {
    std::vector<ActivationRecord> activated;
    Gd22CollisionPhaseAdapter adapter(activated);
    core::Gd22SimulationPipeline::PhaseCallbacks callbacks{};

    bool providerCalled = false;
    bool consumerCalled = false;
    Gd22CollisionFrameOutput consumed{};

    const bool bound = adapter.bind(
        callbacks,
        [&](const core::Gd22PhaseContext&, Gd22CollisionFrameInput& input) {
            providerCalled = true;
            Gd22CollisionCandidateInput accepted;
            accepted.objectType = 1;
            accepted.playerBounds = {0, 0, 20, 20};
            accepted.objectBounds = {10, 10, 10, 10};
            accepted.canTouchObject = true;
            input.candidates.push_back(accepted);

            auto slope = accepted;
            slope.objectType = 0x19;
            slope.adjustedObjectBounds = accepted.objectBounds;
            input.candidates.push_back(slope);

            auto deferred = accepted;
            deferred.objectType = 0;
            input.candidates.push_back(deferred);

            auto secondary = accepted;
            secondary.objectType = 2;
            input.candidates.push_back(secondary);
            secondary.objectType = 0x2f;
            input.candidates.push_back(secondary);

            input.triggers.push_back({7, 1, TriggerKind::CoinPickup, 0, false});
            input.triggers.push_back({8, 1, TriggerKind::TouchTrigger, 1, false});
            input.triggers.push_back({9, 1, TriggerKind::TouchTrigger, 2, true});
            return true;
        },
        [&](const core::Gd22PhaseContext&, const Gd22CollisionFrameOutput& output) {
            consumerCalled = true;
            consumed = output;
            return true;
        });

    assert(bound);
    assert(callbacks[static_cast<std::size_t>(
        core::Gd22Phase::CommandsAndCollisionReset)]);
    assert(callbacks[static_cast<std::size_t>(
        core::Gd22Phase::CollisionChecksAndSpecialUpdates)]);
    assert(!core::Gd22SimulationPipeline::hasAllCallbacks(callbacks));

    const core::Gd22PhaseContext reset{
        core::Gd22Phase::CommandsAndCollisionReset, 2, 0, 1, 1.0 / 240.0,
        1.0 / 240.0, 1.0 / 240.0, 0};
    callbacks[2](reset);
    const core::Gd22PhaseContext collision{
        core::Gd22Phase::CollisionChecksAndSpecialUpdates, 7, 0, 1, 1.0 / 240.0,
        1.0 / 240.0, 1.0 / 240.0, 0};
    callbacks[7](collision);

    assert(providerCalled && consumerCalled);
    assert(consumed.candidateResults.size() == 5);
    assert(consumed.acceptedCandidateIndices.size() == 2);
    assert(consumed.acceptedCandidateIndices[0] == 0);
    assert(consumed.acceptedCandidateIndices[1] == 1);
    assert(consumed.slopeResponseCandidateIndices.size() == 1);
    assert(consumed.slopeResponseCandidateIndices[0] == 1);
    assert(consumed.deferredCandidateIndices.size() == 1);
    assert(consumed.deferredCandidateIndices[0] == 2);
    assert(consumed.secondaryPassCandidateIndices.size() == 2);
    assert(consumed.secondaryPassCandidateIndices[0] == 3);
    assert(consumed.secondaryPassCandidateIndices[1] == 4);
    assert(consumed.orderedTriggers.size() == 2);
    assert(consumed.orderedTriggers[0].candidate.kind == TriggerKind::CoinPickup);
    assert(consumed.orderedTriggers[1].candidate.objectId == 9);
    assert(activated.size() == 1 && activated[0].objectId == 7);

    // The second step suppresses the already activated one-shot coin.
    callbacks[2](reset);
    callbacks[7](collision);
    assert(consumed.orderedTriggers.size() == 1);
    assert(consumed.orderedTriggers[0].candidate.objectId == 9);

    // A failed output consumer must not commit new one-shot activation.
    Gd22CollisionPhaseAdapter failingAdapter(activated);
    core::Gd22SimulationPipeline::PhaseCallbacks failingCallbacks{};
    const bool failingBound = failingAdapter.bind(
        failingCallbacks,
        [](const core::Gd22PhaseContext&, Gd22CollisionFrameInput& input) {
            input.triggers.push_back({77, 1, TriggerKind::Ring, 0, false});
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22CollisionFrameOutput&) {
            return false;
        });
    assert(failingBound);
    failingCallbacks[2](reset);
    failingCallbacks[7](collision);
    assert(activated.size() == 1);

    // The production spatial path queries the player's swept local window and
    // decodes only the selected level-object indices (not the whole stage).
    const std::vector<double> levelX{50, 260, 120, 680, 400, 610, 310};
    GdLevelSpatialIndex spatialIndex(100.0);
    const bool spatialIndexBuilt = spatialIndex.buildFromXPositions(levelX);
    assert(spatialIndexBuilt);
    Gd22CollisionPhaseAdapter spatialAdapter(activated);
    core::Gd22SimulationPipeline::PhaseCallbacks spatialCallbacks{};
    std::vector<std::size_t> loadedIndices;
    Gd22CollisionFrameOutput spatialConsumed{};
    const bool spatialBound = spatialAdapter.bind(
        spatialCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22CollisionFrameInput& input) {
            input.spatialIndex = &spatialIndex;
            input.playerBounds = {390, -10, 20, 20};
            input.sweepDeltaX = 35.0;
            input.broadPhasePadding = 15.0;
            input.maxObjectReach = 40.0;
            input.candidateAtObjectIndex =
                [&](std::size_t objectIndex, Gd22CollisionCandidateInput& candidate) {
                    loadedIndices.push_back(objectIndex);
                    candidate.objectType = 1;
                    candidate.playerBounds = {390, -10, 20, 20};
                    candidate.objectBounds = {395, -5, 10, 10};
                    candidate.canTouchObject = true;
                    return true;
                };
            input.triggerAtObjectIndex =
                [](std::size_t objectIndex, std::optional<TriggerCandidate>& trigger) {
                    if (objectIndex == 4)
                        trigger = TriggerCandidate{404, 1, TriggerKind::Ring, 4, false};
                    return true;
                };
            return true;
        },
        [&](const core::Gd22PhaseContext&, const Gd22CollisionFrameOutput& output) {
            spatialConsumed = output;
            return true;
        });
    assert(spatialBound);
    spatialCallbacks[2](reset);
    spatialCallbacks[7](collision);
    assert(loadedIndices.size() == 1 && loadedIndices[0] == 4);
    assert(spatialConsumed.evaluatedObjectIndices.size() == 1);
    assert(spatialConsumed.evaluatedObjectIndices[0] == 4);
    assert(spatialConsumed.acceptedCandidateIndices.size() == 1);
    assert(spatialConsumed.acceptedCandidateIndices[0] == 4);
    assert(spatialConsumed.orderedTriggers.size() == 1);
    assert(spatialConsumed.orderedTriggers[0].candidate.objectId == 404);

    // The source response switch is downstream of the candidate gates:
    // a bounds-rejected spatial candidate must never reach trigger decoding.
    Gd22CollisionPhaseAdapter rejectedSpatialAdapter(activated);
    core::Gd22SimulationPipeline::PhaseCallbacks rejectedSpatialCallbacks{};
    std::size_t triggerDecodeCalls = 0;
    const bool rejectedSpatialBound = rejectedSpatialAdapter.bind(
        rejectedSpatialCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22CollisionFrameInput& input) {
            input.spatialIndex = &spatialIndex;
            input.playerBounds = {390, -10, 20, 20};
            input.maxObjectReach = 40.0;
            input.candidateAtObjectIndex =
                [](std::size_t, Gd22CollisionCandidateInput& candidate) {
                    candidate.objectType = 1;
                    candidate.playerBounds = {390, -10, 20, 20};
                    candidate.objectBounds = {900, 900, 10, 10};
                    candidate.canTouchObject = true;
                    return true;
                };
            input.triggerAtObjectIndex =
                [&](std::size_t, std::optional<TriggerCandidate>&) {
                    ++triggerDecodeCalls;
                    return true;
                };
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22CollisionFrameOutput&) {
            return true;
        });
    assert(rejectedSpatialBound);
    rejectedSpatialCallbacks[2](reset);
    rejectedSpatialCallbacks[7](collision);
    assert(triggerDecodeCalls == 0);
    return 0;
}
