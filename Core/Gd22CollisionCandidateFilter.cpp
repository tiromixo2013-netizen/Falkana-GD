#include "Gd22CollisionCandidateFilter.h"

namespace falkana::gameplay {
namespace {

// Native collisionCheckObjects() uses four inclusive comparisons on CCRect
// edges. Do not reuse ObjectCollision::intersects(), which intentionally uses
// strict overlap for other gameplay systems and rejects edge-touch contacts.
bool gd22OriginalInclusiveAabbOverlap(const Rect& player, const Rect& object) noexcept {
    const double playerMaxX = player.x + player.width;
    const double playerMaxY = player.y + player.height;
    const double objectMaxX = object.x + object.width;
    const double objectMaxY = object.y + object.height;
    return object.x <= playerMaxX && player.x <= objectMaxX &&
           object.y <= playerMaxY && player.y <= objectMaxY;
}

} // namespace

Gd22CollisionCandidateResult Gd22CollisionCandidateFilter::evaluate(
    const Gd22CollisionCandidateInput& input) noexcept {
    using Status = Gd22CollisionCandidateStatus;
    using Reason = Gd22CollisionCandidateReason;

    if (input.objectType == 7)
        return {Status::Rejected, Reason::UnsupportedObjectType, false};

    if (input.noTouchFlag || input.noCollisionFlag)
        return {Status::Rejected, Reason::SkipFlags, false};

    // Types 0 and 0x15 are appended to a separate per-frame vector before
    // activation, bounds, OBB, or touch checks.
    if (input.objectType == 0 || input.objectType == 0x15)
        return {Status::DeferredToSpecialObjectPass, Reason::None, false};

    if (input.alreadyActivatedByPlayer)
        return {Status::Rejected, Reason::AlreadyActivated, false};

    const bool usesAdjustedBounds = input.objectType == 0x19;
    if (input.objectRadius <= 0.0) {
        const Rect& objectBounds = usesAdjustedBounds
            ? input.adjustedObjectBounds : input.objectBounds;
        if (!gd22OriginalInclusiveAabbOverlap(input.playerBounds, objectBounds))
            return {Status::Rejected, Reason::BoundsMiss, usesAdjustedBounds};
    } else if (!input.circleCollision) {
        return {Status::Rejected, Reason::CircleMiss, false};
    }

    // Original condition: object has OBB and (layer flag is clear OR radius <= 0).
    if (input.hasOrientedBox &&
        (!input.layerDisablesCircleObb || input.objectRadius <= 0.0)) {
        if (!input.hasPlayerObb || !input.hasObjectObb)
            return {Status::IncompleteGeometry, Reason::MissingOrientedBox, usesAdjustedBounds};
        if (!gd22ObbCachedShapesOverlap(input.objectObb, input.playerObb))
            return {Status::Rejected, Reason::OrientedBoxMiss, usesAdjustedBounds};
    }

    if (!input.canTouchObject)
        return {Status::Rejected, Reason::TouchGate, usesAdjustedBounds};

    // collisionCheckObjects() routes these two types to a distinct secondary
    // per-frame vector only after all candidate and canTouchObject gates pass.
    if (input.objectType == 2 || input.objectType == 0x2f)
        return {Status::DeferredToSecondaryObjectPass, Reason::None, usesAdjustedBounds};

    return {Status::Accepted, Reason::None, usesAdjustedBounds};
}

} // namespace falkana::gameplay
