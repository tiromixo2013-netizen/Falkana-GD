#include "Gd22CollisionCandidateFilter.h"

#include <cassert>

using namespace falkana::gameplay;

namespace {

Gd22CollisionCandidateInput baseInput() {
    Gd22CollisionCandidateInput input;
    input.objectType = 1;
    input.playerBounds = {0.0, 0.0, 10.0, 10.0};
    input.objectBounds = {5.0, 5.0, 10.0, 10.0};
    input.adjustedObjectBounds = input.objectBounds;
    input.canTouchObject = true;
    return input;
}

Gd22ObbCachedShape box(float x, float y) {
    return gd22ObbBuildCachedShape({x, y}, 10.0F, 10.0F, 0.0F);
}

} // namespace

int main() {
    {
        auto input = baseInput();
        input.objectType = 7;
        const auto result = Gd22CollisionCandidateFilter::evaluate(input);
        assert(result.status == Gd22CollisionCandidateStatus::Rejected);
        assert(result.reason == Gd22CollisionCandidateReason::UnsupportedObjectType);
    }
    {
        auto input = baseInput();
        input.noTouchFlag = true;
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::SkipFlags);
        input.noTouchFlag = false;
        input.noCollisionFlag = true;
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::SkipFlags);
    }
    {
        auto input = baseInput();
        input.objectType = 0;
        input.alreadyActivatedByPlayer = true;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::DeferredToSpecialObjectPass);
        input.objectType = 0x15;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::DeferredToSpecialObjectPass);
    }
    {
        auto input = baseInput();
        input.alreadyActivatedByPlayer = true;
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::AlreadyActivated);
    }
    {
        auto input = baseInput();
        input.objectBounds = {100.0, 100.0, 10.0, 10.0};
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::BoundsMiss);
    }
    {
        auto input = baseInput();
        input.objectType = 0x19;
        input.objectBounds = {100.0, 100.0, 10.0, 10.0};
        input.adjustedObjectBounds = {5.0, 5.0, 10.0, 10.0};
        const auto result = Gd22CollisionCandidateFilter::evaluate(input);
        assert(result.status == Gd22CollisionCandidateStatus::Accepted);
        assert(result.usedAdjustedBounds);
    }
    {
        auto input = baseInput();
        input.objectType = 2;
        input.objectBounds = {100.0, 100.0, 10.0, 10.0};
        input.adjustedObjectBounds = {5.0, 5.0, 10.0, 10.0};
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::BoundsMiss);
    }
    {
        // The native collisionCheckObjects() AABB gate is inclusive:
        // edge and corner contact are retained for later touch/response gates.
        auto input = baseInput();
        input.playerBounds = {0.0, 0.0, 10.0, 10.0};
        input.objectBounds = {10.0, 2.0, 5.0, 5.0};
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::Accepted);
        input.objectBounds = {2.0, 10.0, 5.0, 5.0};
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::Accepted);
        input.objectBounds = {10.0, 10.0, 5.0, 5.0};
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::Accepted);
        input.objectBounds = {10.01, 2.0, 5.0, 5.0};
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::BoundsMiss);
    }
    {
        auto input = baseInput();
        input.objectRadius = 3.0;
        input.objectBounds = {100.0, 100.0, 10.0, 10.0};
        input.circleCollision = false;
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::CircleMiss);
        input.circleCollision = true;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::Accepted);
    }
    {
        auto input = baseInput();
        input.hasOrientedBox = true;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::IncompleteGeometry);
        input.hasPlayerObb = true;
        input.hasObjectObb = true;
        input.playerObb = box(0.0F, 0.0F);
        input.objectObb = box(5.0F, 5.0F);
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::Accepted);
        input.objectObb = box(100.0F, 100.0F);
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::OrientedBoxMiss);
    }
    {
        auto input = baseInput();
        input.objectRadius = 2.0;
        input.circleCollision = true;
        input.hasOrientedBox = true;
        input.layerDisablesCircleObb = true;
        // The original skips OBB for a positive-radius object when the layer
        // flag is set, so no OBB geometry is required in this branch.
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::Accepted);
        input.objectRadius = 0.0;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::IncompleteGeometry);
    }
    {
        auto input = baseInput();
        input.canTouchObject = false;
        assert(Gd22CollisionCandidateFilter::evaluate(input).reason ==
               Gd22CollisionCandidateReason::TouchGate);
        input.canTouchObject = true;
        input.objectType = 2;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::DeferredToSecondaryObjectPass);
        input.objectType = 0x2f;
        assert(Gd22CollisionCandidateFilter::evaluate(input).status ==
               Gd22CollisionCandidateStatus::DeferredToSecondaryObjectPass);
    }
    return 0;
}
