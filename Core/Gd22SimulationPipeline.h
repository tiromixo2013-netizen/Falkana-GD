#pragma once

#include <array>
#include <cstddef>
#include <functional>

namespace falkana::core {

enum class Gd22Phase : unsigned char {
    SpawnTriggers,
    TimeModifications,
    CommandsAndCollisionReset,
    EffectsPreCollision,
    VelocitySamplingAndEffectTimers,
    DamageAndCollisionBlocks,
    PlayerInternalAndUpdate,
    CollisionChecksAndSpecialUpdates,
    SpawnObjectsAndRotations,
    EndChecksAndSavePositions,
    EffectsPostCollision,
    RepellAndStateObjects,
    StateTriggersAndTweens,
    Camera,
    Snapshots
};

class Gd22SimulationPipeline final {
public:
    using Callback = std::function<void()>;
    using PhaseCallbacks = std::array<Callback, 15>;

    static constexpr std::size_t phaseCount = 15;
    static constexpr std::array<Gd22Phase, phaseCount> order{
        Gd22Phase::SpawnTriggers,
        Gd22Phase::TimeModifications,
        Gd22Phase::CommandsAndCollisionReset,
        Gd22Phase::EffectsPreCollision,
        Gd22Phase::VelocitySamplingAndEffectTimers,
        Gd22Phase::DamageAndCollisionBlocks,
        Gd22Phase::PlayerInternalAndUpdate,
        Gd22Phase::CollisionChecksAndSpecialUpdates,
        Gd22Phase::SpawnObjectsAndRotations,
        Gd22Phase::EndChecksAndSavePositions,
        Gd22Phase::EffectsPostCollision,
        Gd22Phase::RepellAndStateObjects,
        Gd22Phase::StateTriggersAndTweens,
        Gd22Phase::Camera,
        Gd22Phase::Snapshots
    };

    static void run(const PhaseCallbacks& callbacks);
};

} // namespace falkana::core
