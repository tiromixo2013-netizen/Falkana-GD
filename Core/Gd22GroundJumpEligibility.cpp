#include "Gd22GroundJumpEligibility.h"

namespace falkana::gameplay {

GroundJumpRoute Gd22GroundJumpEligibility::evaluate(
    const Gd22GroundJumpInput& input) noexcept {
    const bool bufferedJumpAllowed =
        input.jumpBuffered && (input.ringJumpState || !input.robot);
    const bool platformerGateAllowed =
        !input.platformer || input.platformerSlideGatePassed;

    if (!input.onGround || !bufferedJumpAllowed || input.dashing ||
        !platformerGateAllowed) {
        return GroundJumpRoute::None;
    }

    return input.spider
        ? GroundJumpRoute::SpiderJump
        : GroundJumpRoute::StandardJump;
}

} // namespace falkana::gameplay
