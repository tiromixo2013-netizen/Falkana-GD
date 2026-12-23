#include "Gd22SpawnTriggerPhaseAdapter.h"

#include <array>
#include <cassert>
#include <cmath>
#include <algorithm>

using namespace falkana;
using namespace falkana::gameplay;

int main() {
    std::array<Gd22SpawnTriggerActionState, 3> actions{{
        {0, 0, 0.25, 0.0},
        {0, 1, 0.10, 0.0},
        {0, 0, 1.00, 0.0}
    }};
    std::array<std::size_t, 3> finished{};
    std::size_t consumed = 0;
    Gd22SpawnTriggerPhaseAdapter adapter;
    core::Gd22SimulationPipeline::PhaseCallbacks callbacks{};
    const bool bound = adapter.bind(
        callbacks,
        [&](const core::Gd22PhaseContext&, Gd22SpawnTriggerPhaseInput& input) {
            input.actions = actions;
            return true;
        },
        [&](const core::Gd22PhaseContext&, const Gd22SpawnTriggerPhaseOutput& output) {
            consumed = output.finishedCount;
            assert(output.finishedCount == 1);
            assert(output.finishedIndices[0] == 0);
            assert(output.steppedActions.size() == actions.size());
            // The consumer is the commit point for the updated action mirrors.
            std::copy(output.steppedActions.begin(), output.steppedActions.end(), actions.begin());
            return true;
        });
    assert(bound);

    const core::Gd22PhaseContext context{
        core::Gd22Phase::SpawnTriggers, 0, 0, 1, 0.25, 0.0, 0.25, 0
    };
    callbacks[0](context);
    assert(adapter.lastStepValid());
    assert(consumed == 1);
    assert(actions[0].finishedAt0 == 1);
    assert(actions[1].elapsedAt16 == 0.0);
    assert(std::abs(actions[2].elapsedAt16 - 0.25) < 1e-9);

    const auto beforeRejected = actions;
    Gd22SpawnTriggerPhaseAdapter rejected;
    core::Gd22SimulationPipeline::PhaseCallbacks rejectedCallbacks{};
    const bool rejectedBound = rejected.bind(
        rejectedCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22SpawnTriggerPhaseInput& input) {
            input.actions = actions;
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22SpawnTriggerPhaseOutput&) {
            return false;
        });
    assert(rejectedBound);
    rejectedCallbacks[0](context);
    assert(!rejected.lastStepValid());
    assert(actions[0].finishedAt0 == beforeRejected[0].finishedAt0);
    assert(actions[2].elapsedAt16 == beforeRejected[2].elapsedAt16);
    return 0;
}
