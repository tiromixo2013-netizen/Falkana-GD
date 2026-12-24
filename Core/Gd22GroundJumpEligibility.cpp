#include "Gd22GroundJumpEligibility.h"

#include <cmath>

namespace falkana::gameplay {

GroundJumpRoute Gd22GroundJumpEligibility::evaluate(
    const Gd22GroundJumpInput& input) noexcept {
    const bool bufferedJumpAllowed =
        input.jumpBuffered && (input.ringJumpState || !input.robot);
    const bool platformerGateAllowed =
        !input.platformer || input.platformerSlideGatePassed;
    const float slopeDegrees = std::fabs(input.slopeAngleRadians * 57.296f);
    const bool onSteepPlatformerSlope = input.platformer && input.onSlope &&
        (slopeDegrees >= 80.0f ||
         (slopeDegrees >= 40.0f &&
          (!input.currentSlopeIceStateKnown || input.currentSlopeIsIceBlock)));

    if (!input.onGround || !bufferedJumpAllowed || input.dashing ||
        !platformerGateAllowed || onSteepPlatformerSlope) {
        return GroundJumpRoute::None;
    }

    return input.spider
        ? GroundJumpRoute::SpiderJump
        : GroundJumpRoute::StandardJump;
}

} // namespace falkana::gameplay
