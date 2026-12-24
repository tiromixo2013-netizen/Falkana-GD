#include "falkana/gameplay/collision_pipeline.hpp"

namespace falkana::gameplay {
std::vector<const CollisionCandidate*> CollisionCandidatePipeline::collect(
    const CollisionQuery& query,
    const std::vector<CollisionCandidate>& objects,
    const CollisionCallbacks& callbacks) {
    std::vector<const CollisionCandidate*> result;
    result.reserve(objects.size());
    for (const auto& object : objects) {
        if (!object.body.enabled || object.objectType == 7 ||
            object.excludedFlag28a || object.excludedFlag3ba) continue;

        if (object.objectType == 0 || object.objectType == 0x15) {
            if (callbacks.queueDeferred) callbacks.queueDeferred(object);
            continue;
        }
        if (callbacks.canCollide && !callbacks.canCollide(object)) continue;

        // Original code selects a special rectangle for type 0x19; the adapter
        // supplies that rectangle through body.bounds after applying its 2x2 rule.
        bool broadphaseHit = query.playerBounds.overlaps(object.body.bounds);
        if (object.circleRadius > 0.0f) {
            broadphaseHit = callbacks.circleOverlap &&
                            callbacks.circleOverlap(object);
        }
        if (!broadphaseHit) continue;

        if (object.rotatedCollisionFlag &&
            (!query.rotatedCollisionSetting || object.circleRadius <= 0.0f)) {
            if (!object.orientedBounds.overlaps(query.playerObb)) continue;
        }
        if (callbacks.canTouch && !callbacks.canTouch(object)) continue;
        result.push_back(&object);
    }
    return result;
}

void GroundContactSystem::hit(GroundContactState& state,
                              const CollisionCandidate* object) noexcept {
    state.lastGroundObjectId = object ? object->body.id : 0;
    state.hasGroundObject = object != nullptr;
    state.verticalVelocity = 0.0f;
    state.grounded = true;
}
} // namespace falkana::gameplay
