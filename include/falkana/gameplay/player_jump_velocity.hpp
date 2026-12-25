#pragma once

#include "falkana/gameplay/gameplay_constants.hpp"
#include "falkana/gameplay/player_fall_predicates.hpp"

namespace falkana::gameplay {

struct PlayerJumpVelocityStep {
    float scaleRegisterS8{};
    float frameDeltaS11{};
    int flipMod{1};
    float branchScaleS10{1.0F};
};

// Inputs for the recovered non-flying base-velocity path at Ghidra
// 0x00734DF8–0x00734E20 (ELF VA 0x00634DF8–0x00634E20).
struct PlayerNonFlyingJumpVelocityInput {
    float speedMultiplier{1.0F}; // PlayerObject +0xB54
    float frameDelta{};          // incoming updateJump S11
    bool gravityFlipped{};       // PlayerObject +0x997 / flipMod()
};

// Raw byte gates retain their original offsets until semantic names are proven.
struct NonFlyingRotationGateState {
    double verticalVelocity{};
    bool gravityFlipped{}; // +0x997
    bool flag993{};
    bool flag996{};
    bool flag995{};
    bool flag708{};
    bool flag988{};
    bool flag648{};
    bool flagB40{};
    bool flag9E4{};
};

class PlayerJumpVelocityMath {
public:
    // Register-level arithmetic helper for paths whose S8/S10 values have
    // already been selected by the original branch logic.
    static double addScaledNegativeDelta(
        double currentVerticalVelocity,
        const PlayerJumpVelocityStep& step,
        double precisionScale = kPlayerVelocityPrecisionScale);

    // Reconstructs the non-flying path's S8/S10 setup and FMUL/FNEG order.
    // Branch eligibility (the state gates before 0x00734DF8) remains caller-owned.
    static double addNonFlyingBaseDelta(
        double currentVerticalVelocity,
        const PlayerNonFlyingJumpVelocityInput& input,
        double precisionScale = kPlayerVelocityPrecisionScale);

    // The non-flipped continuation clamps +0x978 to -15.0 before its
    // falling/rotation checks (Ghidra 0x00734E24–0x00734E48).
    static double clampNonFlippedBaseVelocity(
        double currentVerticalVelocity,
        double precisionScale = kPlayerVelocityPrecisionScale);

    // Exact byte-gate sequence after playerIsFalling(-0.25f) at 0x00734E4C.
    // A true result means the caller should invoke runRotateAction(1, 12).
    static bool shouldRunNonFlyingRotation(
        const NonFlyingRotationGateState& state) noexcept;
};

} // namespace falkana::gameplay
