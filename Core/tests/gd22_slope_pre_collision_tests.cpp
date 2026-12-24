#include "Gd22SlopePreCollision.h"

int main() {
    using namespace falkana::gameplay;
    Gd22SlopePreCollisionInput in{};
    in.sameSlopeCollisionId = true;
    auto sameSlope = Gd22SlopePreCollision::evaluate(in);
    if (!sameSlope.allowSlopeResponse || sameSlope.sideCollided ||
        sameSlope.requestBaseCollision || sameSlope.selectAsPotentialSlope) return 6;

    in.sameSlopeCollisionId = false;
    in.slopeBounds = {10, 0, 20, 20};
    in.playerBounds = {8, 4, 4, 8};
    in.playerPosition = {9, 8};
    in.playerSpeed = 10;
    in.deltaTime = 0.016;
    in.wallLeft = true;
    in.floorTop = true;
    auto out = Gd22SlopePreCollision::evaluate(in);
    if (!out.sideCollided || !out.requestBaseCollision || !out.selectAsPotentialSlope || out.allowSlopeResponse) return 1;

    in.playerBounds = {0, 0, 2, 2};
    out = Gd22SlopePreCollision::evaluate(in);
    if (!out.sideCollided || out.requestBaseCollision || out.allowSlopeResponse) return 2;

    in.platformer = true;
    in.onSlope = true;
    out = Gd22SlopePreCollision::evaluate(in);
    if (!out.usedPlatformerEdgeInset) return 3;

    in.onSlope = false;
    in.hasCurrentPotentialSlope = true;
    in.currentPotentialSlopeUphill = false;
    in.currentPotentialSlopeFloorTop = true;
    in.slopePositionX = 10;
    in.currentPotentialSlopeX = 15;
    in.slopeUphill = false;
    in.floorTop = true;
    out = Gd22SlopePreCollision::evaluate(in);
    if (!out.selectAsPotentialSlope) return 4;

    in.currentPotentialSlopeX = 5;
    out = Gd22SlopePreCollision::evaluate(in);
    if (out.selectAsPotentialSlope) return 5;
    return 0;
}
