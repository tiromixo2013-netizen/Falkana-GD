#pragma once

#include <cstdint>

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

} // namespace falkana::gameplay
