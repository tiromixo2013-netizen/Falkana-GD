#include "falkana/gameplay/physics.hpp"
#include "falkana/runtime/worker_pool.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    assert((Aabb{{0, 0}, {10, 10}}).overlaps({{8, 8}, {12, 12}}));
    assert(!(Aabb{{0, 0}, {10, 10}}).overlaps({{11, 11}, {12, 12}}));
    assert((Obb{{0, 0}, {2, 1}, 0}).overlaps({{0, 0}, {2, 1}, 0.785398163f}));
    // Android OBB2D::overlaps1Way (+0x68DA54) uses inclusive projection
    // intervals; exact edge contact is overlap, any positive gap is separation.
    const Obb axisAligned{{0, 0}, {2, 1}, 0};
    assert(axisAligned.overlaps({{4, 0}, {2, 1}, 0}));
    assert(!axisAligned.overlaps({{4.001f, 0}, {2, 1}, 0}));
    assert(axisAligned.overlaps({{0, 2}, {2, 1}, 0}));
    assert(!axisAligned.overlaps({{0, 2.001f}, {2, 1}, 0}));
    // Both directional passes matter for rotated boxes; a single-axis
    // projection pass is not a complete separating-axis test.
    assert((Obb{{0, 0}, {3, 0.25f}, 0.785398163f})
        .overlaps({{0, 0}, {3, 0.25f}, -0.785398163f}));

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

    // Parallel broadphase computes independent contacts but retains source order.
    falkana::runtime::WorkerPool::Options workerOptions;
    workerOptions.maxWorkerThreads = 2;
    workerOptions.reserveOneCoreForSystem = false;
    falkana::runtime::WorkerPool workers(workerOptions);
    std::vector<CollisionBody> denseBodies;
    denseBodies.reserve(1024);
    for (std::uint32_t i = 0; i < 1024; ++i) {
        const bool overlaps = (i % 3U) != 0U;
        denseBodies.push_back(CollisionBody{
            i,
            overlaps ? Aabb{{0.0f, 0.0f}, {1.0f, 1.0f}}
                     : Aabb{{20.0f, 20.0f}, {21.0f, 21.0f}},
            true, true});
    }
    const Aabb broadphasePlayer{{-1.0f, -1.0f}, {2.0f, 2.0f}};
    const auto serialContacts = CollisionSystem::query(broadphasePlayer, denseBodies);
    const auto parallelContacts = CollisionSystem::query(
        broadphasePlayer, denseBodies, &workers, 128U);
    assert(serialContacts.size() == parallelContacts.size());
    for (std::size_t i = 0; i < serialContacts.size(); ++i) {
        assert(serialContacts[i].bodyId == parallelContacts[i].bodyId);
        assert(serialContacts[i].side == parallelContacts[i].side);
        assert(serialContacts[i].penetration == parallelContacts[i].penetration);
    }
    for (std::size_t i = 1; i < parallelContacts.size(); ++i)
        assert(parallelContacts[i - 1].bodyId < parallelContacts[i].bodyId);
    // Independent OBB -> world AABB transforms are also parallelizable.
    std::vector<Obb> orientedObjects;
    orientedObjects.reserve(512);
    for (std::uint32_t i = 0; i < 512; ++i) {
        orientedObjects.push_back(Obb{
            {static_cast<float>(i), static_cast<float>(i % 17U)},
            {2.0f + static_cast<float>(i % 5U), 1.0f},
            static_cast<float>(i % 31U) * 0.071f});
    }
    const auto serialBounds = CollisionSystem::buildAabbSnapshot(orientedObjects);
    const auto parallelBounds = CollisionSystem::buildAabbSnapshot(
        orientedObjects, &workers, 64U);
    assert(serialBounds.size() == parallelBounds.size());
    for (std::size_t i = 0; i < serialBounds.size(); ++i) {
        assert(serialBounds[i].min.x == parallelBounds[i].min.x);
        assert(serialBounds[i].min.y == parallelBounds[i].min.y);
        assert(serialBounds[i].max.x == parallelBounds[i].max.x);
        assert(serialBounds[i].max.y == parallelBounds[i].max.y);
    }
}
