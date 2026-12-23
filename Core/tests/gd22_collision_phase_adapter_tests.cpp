#include "Gd22CollisionPhaseAdapter.h"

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

            auto deferred = accepted;
            deferred.objectType = 0;
            input.candidates.push_back(deferred);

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
    assert(consumed.candidateResults.size() == 2);
    assert(consumed.acceptedCandidateIndices.size() == 1);
    assert(consumed.acceptedCandidateIndices[0] == 0);
    assert(consumed.deferredCandidateIndices.size() == 1);
    assert(consumed.deferredCandidateIndices[0] == 1);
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
    assert(failingAdapter.bind(
        failingCallbacks,
        [](const core::Gd22PhaseContext&, Gd22CollisionFrameInput& input) {
            input.triggers.push_back({77, 1, TriggerKind::Ring, 0, false});
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22CollisionFrameOutput&) {
            return false;
        }));
    failingCallbacks[2](reset);
    failingCallbacks[7](collision);
    assert(activated.size() == 1);
    return 0;
}
