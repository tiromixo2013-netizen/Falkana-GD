#include "falkana/gameplay/player_boundary_collision.hpp"

#include <algorithm>
#include <cmath>

namespace falkana::gameplay {

BoundaryCollisionResult PlayerBoundaryCollision::resolve(
    PlayerBoundaryState& player, const WorldBoundaries& world,
    const BoundaryCollisionPolicy& policy,
    const BoundaryCollisionCallbacks& callbacks) noexcept {
    BoundaryCollisionResult result{};

    if (!std::isfinite(player.position.y) ||
        !std::isfinite(player.halfExtent.y) ||
        player.halfExtent.y < 0.0f ||
        !std::isfinite(player.verticalVelocity)) {
        return result;
    }

    const float lowerLimit = world.floorY + player.halfExtent.y;
    const float upperLimit = world.ceilingY - player.halfExtent.y;
    if (world.floorEnabled && world.ceilingEnabled &&
        (!std::isfinite(lowerLimit) || !std::isfinite(upperLimit) ||
         lowerLimit > upperLimit)) {
        return result;
    }

    if (world.floorEnabled && std::isfinite(world.floorY) &&
        player.position.y - player.halfExtent.y < world.floorY) {
        player.position.y = lowerLimit;
        if (player.verticalVelocity < 0.0f) {
            player.verticalVelocity = 0.0f;
        }
        result.floorContact = true;
        result.positionClamped = true;
        if (callbacks.hitGround) {
            callbacks.hitGround(policy.safeFloorFlip);
        }
    }

    if (world.ceilingEnabled && std::isfinite(world.ceilingY) &&
        player.position.y + player.halfExtent.y > world.ceilingY) {
        player.position.y = upperLimit;
        if (player.verticalVelocity > 0.0f) {
            player.verticalVelocity = 0.0f;
        }
        result.ceilingContact = true;
        result.positionClamped = true;
        if (callbacks.hitCeiling) {
            callbacks.hitCeiling(policy.safeHeadCollision);
        }
        if (policy.ceilingCountsAsGround && callbacks.hitGround) {
            callbacks.hitGround(policy.safeHeadCollision);
        }
    }

    return result;
}

} // namespace falkana::gameplay
