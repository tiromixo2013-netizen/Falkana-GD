#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

namespace falkana::gameplay {

// Exact scalar fields touched by SpawnTriggerAction::step/isFinished
// in Geometry Dash 2.2081. Raw offset names are retained deliberately.
struct Gd22SpawnTriggerActionState {
    std::uint8_t finishedAt0 = 0;  // byte +0
    std::uint8_t skipAt1 = 0;      // byte +1; step() returns when nonzero
    double durationAt8 = 0.0;      // double +8
    double elapsedAt16 = 0.0;     // double +16
};

// SpawnTriggerAction::step(float), ELF 0x8a39c8, 52 bytes.
// The incoming float is converted to double before addition; the updated
// elapsed value is stored before the >= completion comparison result.
inline void gd22SpawnTriggerStep(
    Gd22SpawnTriggerActionState& action, float deltaTime) noexcept {
    if (action.finishedAt0 != 0 || action.skipAt1 != 0) {
        return;
    }

    const double delta = static_cast<double>(deltaTime);
    const double elapsed = action.elapsedAt16 + delta;
    action.elapsedAt16 = elapsed;
    action.finishedAt0 = static_cast<std::uint8_t>(
        elapsed >= action.durationAt8 ? 1 : 0);
}

// SpawnTriggerAction::isFinished(), ELF 0x8a39fc, 8 bytes.
inline bool gd22SpawnTriggerIsFinished(
    const Gd22SpawnTriggerActionState& action) noexcept {
    return action.finishedAt0 != 0;
}

struct Gd22SpawnTriggerQueueStepResult {
    std::size_t finishedCount = 0;
};

// Deterministic portion of GJEffectManager::updateSpawnTriggers:
// step each active record exactly once in source order, then query completion.
// The caller supplies enough index storage for the worst case (one completion
// per action); no heap allocation or unstable erase is performed here.
inline bool gd22StepSpawnTriggerQueue(
    std::span<Gd22SpawnTriggerActionState> actions,
    float deltaTime,
    std::span<std::size_t> finishedIndices,
    Gd22SpawnTriggerQueueStepResult& result) noexcept {
    result.finishedCount = 0;
    if (finishedIndices.size() < actions.size()) {
        return false;
    }

    for (std::size_t i = 0; i < actions.size(); ++i) {
        gd22SpawnTriggerStep(actions[i], deltaTime);
        if (gd22SpawnTriggerIsFinished(actions[i])) {
            finishedIndices[result.finishedCount++] = i;
        }
    }
    return true;
}

} // namespace falkana::gameplay
