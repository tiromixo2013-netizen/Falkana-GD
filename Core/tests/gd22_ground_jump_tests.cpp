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

    // Decompiled PlayerObject::updateJump: platformer slopes at >=80 degrees
    // block the ground-jump route; >=40 degrees also blocks on ice slopes.
    input.jumpBuffered = true;
    input.onSlope = true;
    input.slopeAngleRadians = 80.0f / 57.296f;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 10;

    input.slopeAngleRadians = 50.0f / 57.296f;
    input.currentSlopeIceStateKnown = true;
    input.currentSlopeIsIceBlock = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::StandardJump) return 11;

    input.currentSlopeIsIceBlock = true;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 12;

    input.currentSlopeIceStateKnown = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::None) return 13;

    input.platformer = false;
    if (Gd22GroundJumpEligibility::evaluate(input) !=
        GroundJumpRoute::StandardJump) return 14;

    return 0;
}
