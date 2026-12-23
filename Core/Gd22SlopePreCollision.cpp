#include "Gd22SlopePreCollision.h"

#include <cmath>

namespace falkana::gameplay {
namespace {
bool overlaps(const Rect& a, const Rect& b) noexcept {
    if (!a.valid() || !b.valid())
        return false;
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}
}

Gd22SlopePreCollisionResult Gd22SlopePreCollision::evaluate(
    const Gd22SlopePreCollisionInput& in) noexcept {
    Gd22SlopePreCollisionResult out{};
    // PlayerObject::preSlopeCollision immediately returns false for the
    // already-colliding slope ID, bypassing all side/floor gates and allowing
    // collidedWithSlopeInternal to continue.
    if (in.sameSlopeCollisionId) {
        out.allowSlopeResponse = true;
        return out;
    }
    if (!in.slopeBounds.valid() || !in.playerBounds.valid() ||
        !std::isfinite(in.deltaTime) || !std::isfinite(in.playerSpeed) ||
        !std::isfinite(in.speedMultiplier))
        return out;

    if (in.platformer && (in.onSlope || in.wasOnSlope)) {
        out.usedPlatformerEdgeInset = true;
    }
    const double edgeInset = out.usedPlatformerEdgeInset ? 5.0 : 0.0;
    const double slopeMovement = (in.sideways
        ? in.slopeRealPosition.y - in.slopeLastPosition.y
        : in.slopeRealPosition.x - in.slopeLastPosition.x);
    const double maxMovement = in.playerSpeed * in.speedMultiplier * in.deltaTime;
    const double sideInsetLeft = (in.playerGoingLeft && !in.platformer) ? 1.0 : 0.0;
    const double sideInsetRight = (!in.playerGoingLeft && !in.platformer) ? 1.0 : 0.0;
    const double bottom = in.slopeBounds.y;
    const double top = in.slopeBounds.y + in.slopeBounds.height;

    if (in.wallLeft) {
        const bool movingTowardWall =
            !in.playerGoingLeft || in.platformer || maxMovement > slopeMovement;
        if (movingTowardWall && in.playerPosition.x < in.slopeBounds.x) {
            const double inset = edgeInset + sideInsetLeft;
            const Rect side{in.slopeBounds.x, bottom + inset, 1.0,
                            in.slopeBounds.height - inset * 2.0};
            out.sideCollided = true;
            out.requestBaseCollision = overlaps(in.playerBounds, side);
            const bool hitFloor = in.floorTop
                ? in.playerPosition.y < top
                : in.playerPosition.y > bottom;
            if (hitFloor) {
                const double floorY = in.floorTop ? top - 1.0 : bottom;
                const Rect floor{in.slopeBounds.x + sideInsetLeft, floorY,
                                 in.slopeBounds.width - sideInsetLeft * 2.0, 1.0};
                out.requestBaseCollision = out.requestBaseCollision ||
                    overlaps(in.playerBounds, floor);
            }
        }
    } else {
        const bool movingTowardWall =
            in.playerGoingLeft || in.platformer || maxMovement < slopeMovement;
        if (movingTowardWall &&
            in.playerPosition.x > in.slopeBounds.x + in.slopeBounds.width) {
            const double inset = edgeInset + sideInsetRight;
            const Rect side{in.slopeBounds.x + in.slopeBounds.width - 1.0,
                            bottom + inset, 1.0,
                            in.slopeBounds.height - inset * 2.0};
            out.sideCollided = true;
            out.requestBaseCollision = overlaps(in.playerBounds, side);
        }
    }

    if (!out.sideCollided) {
        const bool hitFloor = in.floorTop
            ? in.playerPosition.y < top
            : in.playerPosition.y > bottom;
        if (hitFloor) {
            const Rect floor{in.slopeBounds.x, in.floorTop ? top - 1.0 : bottom,
                             in.slopeBounds.width, 1.0};
            out.requestBaseCollision = overlaps(in.playerBounds, floor);
        }
    }

    if (!in.onSlope) {
        if (!in.hasCurrentPotentialSlope) {
            out.selectAsPotentialSlope = true;
        } else {
            const bool currentIsFloorTop =
                !in.currentPotentialSlopeUphill || in.currentPotentialSlopeFloorTop;
            const bool newIsFloorTop = !in.slopeUphill || in.floorTop;
            out.selectAsPotentialSlope = currentIsFloorTop && newIsFloorTop
                ? in.currentPotentialSlopeX > in.slopePositionX
                : true;
        }
    }
    // Decompiled preSlopeCollision returns true (skip slope response) when the
    // full rectangles do not overlap, or when a side collision was selected.
    out.allowSlopeResponse = overlaps(in.slopeBounds, in.playerBounds) &&
                             !out.sideCollided;
    return out;
}

} // namespace falkana::gameplay
