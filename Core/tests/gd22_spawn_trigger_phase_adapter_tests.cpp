#include "Gd22SpawnTriggerPhaseAdapter.h"

#include <array>
#include <cassert>
#include <cmath>
#include <algorithm>
#include <cstddef>
#include <cstring>

using namespace falkana;
using namespace falkana::gameplay;

int main() {
    std::array<Gd22SpawnTriggerActionState, 3> actions{{
        {0, 0, 0.25, 0.0},
        {0, 1, 0.10, 0.0},
        {0, 0, 1.00, 0.0}
    }};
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
    std::array<std::byte, 24> rawActionA{};
    std::array<std::byte, 24> rawActionB{};
    const double rawDurationA = 0.25;
    const double rawDurationB = 1.0;
    const std::uint8_t rawSkipB = 1;
    std::memcpy(rawActionA.data() + 8, &rawDurationA, sizeof(rawDurationA));
    std::memcpy(rawActionB.data() + 1, &rawSkipB, 1);
    std::memcpy(rawActionB.data() + 8, &rawDurationB, sizeof(rawDurationB));
    std::array<std::span<std::byte>, 2> rawViews{rawActionA, rawActionB};
    Gd22SpawnTriggerPhaseAdapter rawAdapter;
    core::Gd22SimulationPipeline::PhaseCallbacks rawCallbacks{};
    std::size_t rawFinishedCount = 0;
    const bool rawBound = rawAdapter.bind(
        rawCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22SpawnTriggerPhaseInput& input) {
            input.originalActionBytes = rawViews;
            return true;
        },
        [&](const core::Gd22PhaseContext&, const Gd22SpawnTriggerPhaseOutput& output) {
            rawFinishedCount = output.finishedCount;
            assert(output.finishedCount == 1);
            assert(output.finishedIndices[0] == 0);
            return true;
        });
    assert(rawBound);
    rawCallbacks[0](context);
    assert(rawAdapter.lastStepValid());
    assert(rawFinishedCount == 1);
    falkana::gameplay::Gd22SpawnTriggerActionState rawSnapshot{};
    const bool rawReadA = falkana::gd22081::abi::SpawnTriggerActionBytes::read(
        rawActionA, rawSnapshot);
    assert(rawReadA);
    assert(rawSnapshot.finishedAt0 == 1);
    assert(rawSnapshot.elapsedAt16 == 0.25);
    const bool rawReadB = falkana::gd22081::abi::SpawnTriggerActionBytes::read(
        rawActionB, rawSnapshot);
    assert(rawReadB);
    assert(rawSnapshot.elapsedAt16 == 0.0);

    const auto rawBeforeReject = rawActionA;
    Gd22SpawnTriggerPhaseAdapter rawRejected;
    core::Gd22SimulationPipeline::PhaseCallbacks rawRejectedCallbacks{};
    const bool rawRejectedBound = rawRejected.bind(
        rawRejectedCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22SpawnTriggerPhaseInput& input) {
            input.originalActionBytes = rawViews;
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22SpawnTriggerPhaseOutput&) {
            return false;
        });
    assert(rawRejectedBound);
    rawRejectedCallbacks[0](context);
    assert(!rawRejected.lastStepValid());
    assert(rawActionA == rawBeforeReject);

    return 0;
}
