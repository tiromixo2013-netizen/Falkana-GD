#pragma once

#include "falkana/gameplay/physics.hpp"

#include <functional>

namespace falkana::gameplay {

// Evidence-backed boundary adapter for GJBaseGameLayer::checkCollisions
// (VA 0x00994970). Coordinates are explicit world-space inputs; raw object
// offsets and mode predicates are deliberately not guessed here.
struct PlayerBoundaryState {
    Vec2 position{};
    Vec2 halfExtent{};
    float verticalVelocity{};
};

struct WorldBoundaries {
    float floorY{};
    float ceilingY{};
    bool floorEnabled{true};
    bool ceilingEnabled{true};
};

struct BoundaryCollisionPolicy {
    // The original safe-flip and safe-head predicates are supplied by the
    // integration layer after their flag/offset mappings are recovered.
    bool safeFloorFlip{};
    bool safeHeadCollision{};
    bool ceilingCountsAsGround{};
};

struct BoundaryCollisionCallbacks {
    std::function<void(bool safeFlip)> hitGround;
    std::function<void(bool safeHead)> hitCeiling;
};

struct BoundaryCollisionResult {
    bool floorContact{};
    bool ceilingContact{};
    bool positionClamped{};
};

class PlayerBoundaryCollision {
public:
    // Resolves only world floor/ceiling boundaries. Object buckets and object
    // collision candidates remain in CollisionCandidatePipeline.
    [[nodiscard]] static BoundaryCollisionResult resolve(
        PlayerBoundaryState&, const WorldBoundaries&,
        const BoundaryCollisionPolicy& = {},
        const BoundaryCollisionCallbacks& = {}) noexcept;
};

} // namespace falkana::gameplay
