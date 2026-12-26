#include "falkana/gameplay/collision_pipeline.hpp"
#include <algorithm>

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

        // Keep the type-specific rectangle selection at the engine boundary.
        // For type 0x19 the callback can reproduce the original special-rect rule.
        // The original asks GameObject::getObjectRect(2, 2) only for type 0x19.
        // All other candidates use their ordinary object bounds.
        const Aabb objectBounds =
            object.specialRectType19 && callbacks.collisionBounds
                ? callbacks.collisionBounds(object)
                : object.body.bounds;
        bool broadphaseHit = query.playerBounds.overlaps(objectBounds);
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

CollisionImmediatePassResult CollisionImmediatePass::run(
    CollisionQuery query, const std::vector<CollisionCandidate>& objects,
    const CollisionCallbacks& collectionCallbacks,
    const CollisionImmediatePassCallbacks& passCallbacks) {
    CollisionImmediatePassResult result{};
    const auto candidates = CollisionCandidatePipeline::collect(
        query, objects, collectionCallbacks);
    result.collected = candidates.size();

    // checkCollisions processes the immediate candidate array from the end.
    for (auto it = candidates.rbegin(); it != candidates.rend(); ++it) {
        const CollisionCandidate& candidate = **it;
        const bool eligible = passCallbacks.canResolve
            ? passCallbacks.canResolve(candidate, query)
            : query.playerBounds.overlaps(candidate.body.bounds);
        if (!eligible || !passCallbacks.resolve) continue;

        passCallbacks.resolve(candidate);
        ++result.resolved;
        if (passCallbacks.refreshPlayerBounds)
            passCallbacks.refreshPlayerBounds(query);
    }
    return result;
}

void GroundContactSystem::hit(GroundContactState& state,
                              const CollisionCandidate* object,
                              bool param2,
                              const GroundContactCallbacks& callbacks) noexcept {
    // The original reads a signed 16-bit GameObject field at +0x3e6.
    const std::int32_t eventId = object
        ? static_cast<std::int32_t>(object->groundEventId) : 0;
    state.lastGroundEventId = eventId;
    state.hasGroundObject = object != nullptr;
    state.fieldAf8 = false;
    state.verticalVelocity = 0.0f;
    state.fieldAe9 = false;

    if (callbacks.playerIsFalling && callbacks.gameEventTriggered) {
        if (callbacks.playerIsFalling(-14.0f)) callbacks.gameEventTriggered(5, static_cast<std::uint32_t>(eventId));
        else if (callbacks.playerIsFalling(-8.0f)) callbacks.gameEventTriggered(4, static_cast<std::uint32_t>(eventId));
        else if (callbacks.playerIsFalling(-4.0f)) callbacks.gameEventTriggered(3, static_cast<std::uint32_t>(eventId));
        else if (callbacks.playerIsFalling(-1.0f))
            callbacks.gameEventTriggered(state.field9e4 ? 1 : 2, static_cast<std::uint32_t>(eventId));
    }

    // Directly observed state writes near the end of PlayerObject::hitGround.
    state.field9e4 = true;
    state.fieldA01 = !param2;
    state.field7c8 = true;
    state.fieldAac = 2;
}

void GroundContactSystem::hitBoundary(
    GroundContactState& state, bool safeFlip,
    const GroundContactCallbacks& callbacks) noexcept {
    hit(state, nullptr, safeFlip, callbacks);
}

} // namespace falkana::gameplay
