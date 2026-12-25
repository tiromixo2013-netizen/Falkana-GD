#pragma once

namespace falkana::gameplay {

// Exact entry-time scaling prefix recovered from PlayerObject::updateMove(float).
// The original byte fields remain raw-offset inputs until their broader semantics
// are established from additional PlayerObject routines.
struct PlayerMoveDeltaInput {
    float timeModifier9CC{};       // PlayerObject +0x9CC (float)
    double timeScale798{};         // PlayerObject +0x798 (double)
    float angle5E0{};              // PlayerObject +0x5E0 (float)
    bool flag988{};                // PlayerObject +0x988
    bool flag67C{};                // PlayerObject +0x67C
    bool flag990{};                // PlayerObject +0x990
};

struct PlayerCurrentXVelocityInput {
    bool flagB40{};                // PlayerObject +0xB40
    float timeModifier9CC{};       // PlayerObject +0x9CC (float)
    double timeScale798{};         // PlayerObject +0x798 (double)
    double storedVelocityAC8{};    // PlayerObject +0xAC8 (double)
};

struct PlayerMoveDeltaResult {
    double scaledDelta{};
    bool cosineModifierApplied{};
};

class PlayerMoveDeltaMath {
public:
    // Mirrors the instruction order at Ghidra 0x0072B2A8–0x0072B2E0
    // and the conditional cosf path at 0x0072B998–0x0072B9B8.
    static PlayerMoveDeltaResult calculate(const PlayerMoveDeltaInput&) noexcept;

    // Exact PlayerObject::getCurrentXVelocity() selection at Ghidra 0x00722B1C:
    // use +0xAC8 when +0xB40 is set; otherwise use float(+0x9CC) * double(+0x798).
    static double currentXVelocity(const PlayerCurrentXVelocityInput&) noexcept;
};

} // namespace falkana::gameplay
