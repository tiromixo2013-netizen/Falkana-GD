#include "falkana/gameplay/player_boundary_collision.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    PlayerBoundaryState player{{0.0f, -12.0f}, {2.0f, 5.0f}, -7.0f};
    WorldBoundaries world{-10.0f, 100.0f};
    bool groundCalled = false;
    bool safeFlip = false;
    BoundaryCollisionCallbacks callbacks;
    callbacks.hitGround = [&](bool safe) {
        groundCalled = true;
        safeFlip = safe;
    };

    BoundaryCollisionPolicy policy;
    policy.safeFloorFlip = true;
    auto result = PlayerBoundaryCollision::resolve(player, world, policy, callbacks);
    assert(result.floorContact && result.positionClamped);
    assert(!result.ceilingContact);
    assert(std::fabs(player.position.y - (-5.0f)) < 0.0001f);
    assert(player.verticalVelocity == 0.0f);
    assert(groundCalled && safeFlip);

    player = {{0.0f, 110.0f}, {2.0f, 5.0f}, 4.0f};
    bool ceilingCalled = false;
    bool safeHead = false;
    callbacks.hitCeiling = [&](bool safe) {
        ceilingCalled = true;
        safeHead = safe;
    };
    policy.safeHeadCollision = true;
    result = PlayerBoundaryCollision::resolve(player, world, policy, callbacks);
    assert(result.ceilingContact && result.positionClamped);
    assert(std::fabs(player.position.y - 95.0f) < 0.0001f);
    assert(player.verticalVelocity == 0.0f);
    assert(ceilingCalled && safeHead);

    player = {{0.0f, 0.0f}, {2.0f, 5.0f}, 3.0f};
    world.floorEnabled = false;
    world.ceilingEnabled = false;
    result = PlayerBoundaryCollision::resolve(player, world);
    assert(!result.floorContact && !result.ceilingContact);
    assert(!result.positionClamped);
    assert(player.position.y == 0.0f && player.verticalVelocity == 3.0f);

    player = {{0.0f, -100.0f}, {2.0f, 5.0f}, -2.0f};
    world = {-10.0f, -20.0f};
    result = PlayerBoundaryCollision::resolve(player, world);
    assert(!result.floorContact && !result.ceilingContact);
    return 0;
}
