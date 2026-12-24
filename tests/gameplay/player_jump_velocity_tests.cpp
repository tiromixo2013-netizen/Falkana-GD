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

    // Branch selection is external; this helper only applies the selected scale.
    PlayerJumpVelocityStep alternateStep = normalStep;
    alternateStep.branchScaleS10 = 0.6F;
    const double alternate = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, alternateStep);
    assert(alternate != normal);
    return 0;
}
