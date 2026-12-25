#include "falkana/gameplay/player_jump_velocity.hpp"

#include "falkana/gameplay/player_collision_contacts.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    const PlayerJumpVelocityStep normalStep{
        .scaleRegisterS8 = 1.25F,
        .frameDeltaS11 = 0.125F,
        .flipMod = 1,
        .branchScaleS10 = 0.8F,
    };

    float expectedScaled = normalStep.scaleRegisterS8 * normalStep.frameDeltaS11;
    expectedScaled = expectedScaled * static_cast<float>(normalStep.flipMod);
    expectedScaled = expectedScaled * normalStep.branchScaleS10;
    const float expectedDelta = -expectedScaled;
    const double expected = PlayerCollisionContacts::addToYVelocity(
        2.0, static_cast<double>(expectedDelta));

    const double normal = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, normalStep);
    assert(normal == expected);

    PlayerJumpVelocityStep flippedStep = normalStep;
    flippedStep.flipMod = -1;
    float flippedScaled = flippedStep.scaleRegisterS8 * flippedStep.frameDeltaS11;
    flippedScaled = flippedScaled * static_cast<float>(flippedStep.flipMod);
    flippedScaled = flippedScaled * flippedStep.branchScaleS10;
    const float flippedDelta = -flippedScaled;
    const double flippedExpected = PlayerCollisionContacts::addToYVelocity(
        2.0, static_cast<double>(flippedDelta));
    const double flipped = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, flippedStep);
    assert(flipped == flippedExpected);
    assert(normal < 2.0);
    assert(flipped > 2.0);

    PlayerJumpVelocityStep alternateStep = normalStep;
    alternateStep.branchScaleS10 = 0.6F;
    const double alternate = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, alternateStep);
    assert(alternate != normal);

    // Exact non-flying register setup: S8 = 0.9581990242f * +0xB54
    // (unless +0xB54 is exactly 1), S11 = frame delta, flipMod = +/-1,
    // S10 = 0.6000000238f, then FNEG and addToYVelocity.
    const PlayerNonFlyingJumpVelocityInput baseInput{
        .speedMultiplier = 1.0F,
        .frameDelta = 0.125F,
        .gravityFlipped = false,
    };
    float baseScaled = kNonFlyingJumpBaseScale * baseInput.frameDelta;
    baseScaled = baseScaled * 1.0F;
    baseScaled = baseScaled * kNonFlyingJumpBranchScale;
    const double baseExpected = PlayerCollisionContacts::addToYVelocity(
        3.0, static_cast<double>(-baseScaled));
    const double baseResult = PlayerJumpVelocityMath::addNonFlyingBaseDelta(
        3.0, baseInput);
    assert(baseResult == baseExpected);

    PlayerNonFlyingJumpVelocityInput boostedInput = baseInput;
    boostedInput.speedMultiplier = 1.2F;
    float boostedScale = kNonFlyingJumpBaseScale * boostedInput.speedMultiplier;
    float boostedScaled = boostedScale * boostedInput.frameDelta;
    boostedScaled = boostedScaled * 1.0F;
    boostedScaled = boostedScaled * kNonFlyingJumpBranchScale;
    const double boostedExpected = PlayerCollisionContacts::addToYVelocity(
        3.0, static_cast<double>(-boostedScaled));
    assert(PlayerJumpVelocityMath::addNonFlyingBaseDelta(3.0, boostedInput) ==
        boostedExpected);
    assert(boostedExpected != baseExpected);

    PlayerNonFlyingJumpVelocityInput invertedInput = baseInput;
    invertedInput.gravityFlipped = true;
    float invertedScaled = kNonFlyingJumpBaseScale * invertedInput.frameDelta;
    invertedScaled = invertedScaled * -1.0F;
    invertedScaled = invertedScaled * kNonFlyingJumpBranchScale;
    const double invertedExpected = PlayerCollisionContacts::addToYVelocity(
        3.0, static_cast<double>(-invertedScaled));
    assert(PlayerJumpVelocityMath::addNonFlyingBaseDelta(3.0, invertedInput) ==
        invertedExpected);
    assert(invertedExpected > baseExpected);

    // Non-flipped branch compares +0x978 against the double -15.0 and
    // invokes setYVelocity only when the value is below that limit.
    assert(PlayerJumpVelocityMath::clampNonFlippedBaseVelocity(-16.25) == -15.0);
    assert(PlayerJumpVelocityMath::clampNonFlippedBaseVelocity(-15.0) == -15.0);
    assert(PlayerJumpVelocityMath::clampNonFlippedBaseVelocity(-12.5) == -12.5);

    NonFlyingRotationGateState rotationGate{.verticalVelocity = -1.0};
    assert(PlayerJumpVelocityMath::shouldRunNonFlyingRotation(rotationGate));
    rotationGate.flag993 = true;
    assert(!PlayerJumpVelocityMath::shouldRunNonFlyingRotation(rotationGate));
    rotationGate.flag993 = false;
    rotationGate.flagB40 = true;
    rotationGate.flag9E4 = true;
    assert(!PlayerJumpVelocityMath::shouldRunNonFlyingRotation(rotationGate));
    rotationGate.flag9E4 = false;
    assert(PlayerJumpVelocityMath::shouldRunNonFlyingRotation(rotationGate));
    rotationGate.gravityFlipped = true;
    rotationGate.verticalVelocity = 1.0;
    assert(PlayerJumpVelocityMath::shouldRunNonFlyingRotation(rotationGate));
    rotationGate.verticalVelocity = 0.0;
    assert(!PlayerJumpVelocityMath::shouldRunNonFlyingRotation(rotationGate));

    return 0;
}
