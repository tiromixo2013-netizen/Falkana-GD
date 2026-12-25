#include "falkana/gameplay/player_jump_velocity.hpp"

#include "falkana/gameplay/player_collision_contacts.hpp"

namespace falkana::gameplay {

double PlayerJumpVelocityMath::addScaledNegativeDelta(
    double currentVerticalVelocity,
    const PlayerJumpVelocityStep& step,
    double precisionScale) {
    float scaled = step.scaleRegisterS8 * step.frameDeltaS11;
    scaled = scaled * static_cast<float>(step.flipMod);
    scaled = scaled * step.branchScaleS10;
    const float negativeDelta = -scaled;

    return PlayerCollisionContacts::addToYVelocity(
        currentVerticalVelocity,
        static_cast<double>(negativeDelta),
        precisionScale);
}

double PlayerJumpVelocityMath::addNonFlyingBaseDelta(
    double currentVerticalVelocity,
    const PlayerNonFlyingJumpVelocityInput& input,
    double precisionScale) {
    // LDR S10, [literal 0x00735CFC] -> 0.9581990242f; MOV S8, S10.
    float scaleRegisterS8 = kNonFlyingJumpBaseScale;
    // The original skips FMUL when +0xB54 compares equal to exactly 1.0f.
    if (input.speedMultiplier != 1.0F) {
        scaleRegisterS8 = scaleRegisterS8 * input.speedMultiplier;
    }

    // 0x00734DF8: S8 *= S11; FLIPMOD() returns +1 or -1.
    float scaled = scaleRegisterS8 * input.frameDelta;
    scaled = scaled * (input.gravityFlipped ? -1.0F : 1.0F);
    // S10 was loaded with 0.6000000238f at 0x00734D58.
    scaled = scaled * kNonFlyingJumpBranchScale;
    const float negativeDelta = -scaled;

    // FCVT D,S followed by addToYVelocity -> setYVelocity quantization.
    return PlayerCollisionContacts::addToYVelocity(
        currentVerticalVelocity,
        static_cast<double>(negativeDelta),
        precisionScale);
}

double PlayerJumpVelocityMath::clampNonFlippedBaseVelocity(
    double currentVerticalVelocity,
    double precisionScale) {
    // FCMP against the binary double -15.0; only the less-than path calls
    // setYVelocity with -15.0. The already-quantized value otherwise passes through.
    if (currentVerticalVelocity < -15.0) {
        return PlayerCollisionContacts::setYVelocity(-15.0, precisionScale);
    }
    return currentVerticalVelocity;
}

} // namespace falkana::gameplay
