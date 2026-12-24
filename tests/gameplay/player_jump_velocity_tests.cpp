#include "falkana/gameplay/player_jump_velocity.hpp"

#include "falkana/gameplay/player_collision_contacts.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    const float baseScale = 1.25F;
    const float frameDelta = 0.125F;
    const float branchScale = 0.8F;

    float expectedScaled = baseScale * frameDelta;
    expectedScaled = expectedScaled * 1.0F;
    expectedScaled = expectedScaled * branchScale;
    const float expectedDelta = -expectedScaled;
    const double expected = PlayerCollisionContacts::addToYVelocity(
        2.0, static_cast<double>(expectedDelta));

    const double normal = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, baseScale, frameDelta, 1, branchScale);
    assert(normal == expected);

    float flippedScaled = baseScale * frameDelta;
    flippedScaled = flippedScaled * -1.0F;
    flippedScaled = flippedScaled * branchScale;
    const float flippedDelta = -flippedScaled;
    const double flippedExpected = PlayerCollisionContacts::addToYVelocity(
        2.0, static_cast<double>(flippedDelta));
    const double flipped = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, baseScale, frameDelta, -1, branchScale);
    assert(flipped == flippedExpected);
    assert(normal < 2.0);
    assert(flipped > 2.0);

    // The branch helper accepts branch-selected scales; it does not infer
    // which updateJump state predicate selected them.
    const double alternate = PlayerJumpVelocityMath::addScaledNegativeDelta(
        2.0, baseScale, frameDelta, 1, 0.6F);
    assert(alternate != normal);
    return 0;
}
