#include "Gd22GroundJumpEligibility.h"

using falkana::gameplay::Gd22GroundJumpEligibility;
using falkana::gameplay::Gd22GroundJumpInput;
using falkana::gameplay::GroundJumpRoute;

int main() {
    Gd22GroundJumpInput input{};
    input.onGround = true;
    input.jumpBuffered = true;

    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::StandardJump) return 1;

    input.spider = true;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::SpiderJump) return 2;

    input.spider = false;
    input.robot = true;
    input.ringJumpState = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 3;

    input.ringJumpState = true;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::StandardJump) return 4;

    input.dashing = true;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 5;

    input.dashing = false;
    input.robot = false;
    input.platformer = true;
    input.platformerSlideGatePassed = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 6;

    input.platformerSlideGatePassed = true;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::StandardJump) return 7;

    input.onGround = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 8;

    input.onGround = true;
    input.jumpBuffered = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 9;

    return 0;
}
