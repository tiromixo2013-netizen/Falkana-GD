#include "falkana/gameplay/physics.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    assert((Aabb{{0, 0}, {10, 10}}).overlaps({{8, 8}, {12, 12}}));
    assert(!(Aabb{{0, 0}, {10, 10}}).overlaps({{11, 11}, {12, 12}}));
    assert((Obb{{0, 0}, {2, 1}, 0}).overlaps({{0, 0}, {2, 1}, 0.785398163f}));

    PlayerState player;
    player.position = {0, 10};
    player.velocity = {0, -5};
    CollisionBody floor{7, {{-20, 0}, {20, 2}}, true, true};

    auto hit = CollisionSystem::detectAabb({{-2, 1}, {2, 5}}, floor);
    if (!hit) {
        return 1;
    }
    if (hit->side != ContactSide::Top) {
        return 2;
    }

    CollisionSystem::resolve(player, *hit);
    assert(player.grounded && player.velocity.y == 0);

    MotionTuning tuning;
    tuning.gravityAcceleration = 10;
    tuning.maxSubstepSeconds = 1.0f / 120.0f;
    PlayerMotionSystem motion(tuning);
    PlayerState falling;
    falling.position = {0, 10};
    motion.update(falling, 1.0f / 60.0f);
    assert(falling.position.y < 10 && falling.previousPosition.y == 10);
}
