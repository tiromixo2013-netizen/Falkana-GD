#pragma once
#include "falkana/gameplay/physics.hpp"
#include <functional>
#include <vector>

namespace falkana::gameplay {

// Adapter for the recovered GJBaseGameLayer::collisionCheckObjects loop.
// Engine-specific virtual calls (circle tests, object eligibility, touch rules)
// are injected so this module remains independent of Cocos/Axmol.
struct CollisionCandidate {
    CollisionBody body;
    int objectType{};
    bool excludedFlag28a{};
    bool excludedFlag3ba{};
    bool specialRectType19{};
    bool rotatedCollisionFlag{};
    float circleRadius{};
    Obb orientedBounds{};
};

struct CollisionQuery {
    Aabb playerBounds{};
    Obb playerObb{};
    bool rotatedCollisionSetting{};
};

struct CollisionCallbacks {
    std::function<bool(const CollisionCandidate&)> canCollide;
    std::function<bool(const CollisionCandidate&)> circleOverlap;
    std::function<bool(const CollisionCandidate&)> canTouch;
    std::function<void(const CollisionCandidate&)> queueDeferred;
};

class CollisionCandidatePipeline {
public:
    // Type 7 and the two recovered per-object flags are filtered first.
    // Types 0 and 0x15 are deferred into a separate queue in the original.
    [[nodiscard]] static std::vector<const CollisionCandidate*> collect(
        const CollisionQuery&, const std::vector<CollisionCandidate>&,
        const CollisionCallbacks&);
};

struct GroundContactState {
    std::uint32_t lastGroundObjectId{};
    bool hasGroundObject{};
    bool grounded{};
    float verticalVelocity{};
};
class GroundContactSystem {
public:
    // Recovered hitGround core: records object ID (0 for null), clears Y velocity,
    // and marks the player grounded. Presentation/events stay in engine adapters.
    static void hit(GroundContactState&, const CollisionCandidate* object) noexcept;
};
} // namespace falkana::gameplay
