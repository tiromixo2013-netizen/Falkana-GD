#include "falkana/gameplay/player_collision_motion.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    PlayerCollisionToleranceInput tolerance;
    tolerance.platformerMode = true;
    tolerance.flipMod = 1;
    assert(PlayerCollisionMotion::verticalTolerance(tolerance) == 5.0);

    tolerance.field989 = true;
    tolerance.extraTolerance = 2.5;
    assert(PlayerCollisionMotion::verticalTolerance(tolerance) == 12.5);

    tolerance.field988 = true;
    assert(PlayerCollisionMotion::verticalTolerance(tolerance) == 12.5);

    tolerance.verticalCounter = 1;
    assert(PlayerCollisionMotion::verticalTolerance(tolerance) == 17.5);

    tolerance.platformerMode = false;
    tolerance.flying = true;
    tolerance.field989 = false;
    tolerance.field988 = false;
    tolerance.verticalCounter = 0;
    tolerance.flipMod = -1;
    assert(PlayerCollisionMotion::verticalTolerance(tolerance) == -6.0);

    tolerance.flying = false;
    assert(PlayerCollisionMotion::verticalTolerance(tolerance) == -10.0);

    MovingObjectAxisMotionInput motion;
    motion.axis = PlayerCollisionAxis::Vertical;
    motion.playerAxisPosition = 50.0;
    motion.objectPreviousAxis = 20.0;
    motion.objectCurrentAxis = 30.0;
    motion.scalePositionDelta = 3.0;
    motion.deltaSeconds = 0.5;
    auto result = PlayerCollisionMotion::movingObjectAxisMotion(motion);
    assert(result.axis == PlayerCollisionAxis::Vertical);
    assert(result.adjustedPreviousAxis == 17.0);
    assert(result.currentAxis == 30.0);
    assert(result.moving && result.velocityValid);
    assert(std::abs(result.relativeVelocity - 26.0) < 1e-9);

    motion.playerAxisPosition = 10.0;
    result = PlayerCollisionMotion::movingObjectAxisMotion(motion);
    assert(result.adjustedPreviousAxis == 23.0);
    assert(std::abs(result.relativeVelocity - 14.0) < 1e-9);

    motion.scalePositionDelta = 0.0;
    motion.objectPreviousAxis = 30.0;
    motion.objectCurrentAxis = 30.0;
    result = PlayerCollisionMotion::movingObjectAxisMotion(motion);
    assert(!result.moving && !result.velocityValid && result.relativeVelocity == 0.0);

    motion.objectPreviousAxis = 10.0;
    motion.objectCurrentAxis = 20.0;
    motion.deltaSeconds = 0.0;
    result = PlayerCollisionMotion::movingObjectAxisMotion(motion);
    assert(result.moving && !result.velocityValid);
    return 0;
}
