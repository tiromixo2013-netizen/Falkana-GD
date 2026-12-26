#include "falkana/gameplay/player_collision_motion.hpp"

namespace falkana::gameplay {

double PlayerCollisionMotion::verticalTolerance(
    const PlayerCollisionToleranceInput& input) noexcept {
    double tolerance =
        (!input.platformerMode || input.field989 || input.field988) ? 10.0 : 5.0;
    if (input.verticalCounter > 0) tolerance = 15.0;

    double signedTolerance = static_cast<double>(input.flipMod) * tolerance;
    if (input.flying && !input.platformerMode) {
        signedTolerance = static_cast<double>(input.flipMod) * 6.0;
    }
    if (input.field989) {
        signedTolerance += static_cast<double>(input.flipMod) * input.extraTolerance;
    }
    return signedTolerance;
}

MovingObjectAxisMotion PlayerCollisionMotion::movingObjectAxisMotion(
    const MovingObjectAxisMotionInput& input) noexcept {
    MovingObjectAxisMotion result{};
    result.axis = input.axis;
    result.currentAxis = input.objectCurrentAxis;
    result.adjustedPreviousAxis = input.objectPreviousAxis;

    if (input.scalePositionDelta != 0.0) {
        if (input.objectCurrentAxis <= input.playerAxisPosition) {
            result.adjustedPreviousAxis -= input.scalePositionDelta;
        } else {
            result.adjustedPreviousAxis += input.scalePositionDelta;
        }
    }

    result.moving = result.currentAxis != result.adjustedPreviousAxis;
    if (result.moving && input.deltaSeconds > 0.0) {
        result.relativeVelocity =
            (result.currentAxis - result.adjustedPreviousAxis) / input.deltaSeconds;
        result.velocityValid = true;
    }
    return result;
}

} // namespace falkana::gameplay
