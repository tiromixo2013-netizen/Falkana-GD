#pragma once

#include "Gd22SpawnTriggerPhaseAdapter.h"
#include "Gd22CollisionPhaseAdapter.h"
#include "Gd22PlayerMotionPhaseAdapter.h"
#include "Gd22081TimeWarpPhaseAdapter.h"

#include <functional>
#include <vector>

namespace falkana::gameplay {

// Owns the four existing phase adapters as one lifetime-safe unit.
// Providers must expose verified live game state; this bundle never fabricates it.
class Gd22GameplayAdapterBundle final {
public:
    struct Providers final {
        Gd22SpawnTriggerPhaseAdapter::InputProvider spawnInput;
        Gd22SpawnTriggerPhaseAdapter::OutputConsumer spawnOutput;
        Gd22081TimeWarpPhaseAdapter::InputProvider timewarpInput;
        Gd22081TimeWarpPhaseAdapter::OutputConsumer timewarpOutput;
        Gd22CollisionPhaseAdapter::InputProvider collisionInput;
        Gd22CollisionPhaseAdapter::OutputConsumer collisionOutput;
        Gd22PlayerMotionPhaseAdapter::InputProvider playerInput;
        Gd22PlayerMotionPhaseAdapter::OutputConsumer playerOutput;
        // Reads the same live GJBaseGameLayer timewarp field used by timewarpInput.
        std::function<double()> currentTimewarp;
    };

    // Binds six verified phase slots. Existing callbacks for all other phases
    // are preserved and remain the responsibility of their owning systems.
    bool bind(core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
              Providers providers);

    bool isBound() const noexcept { return bound_; }
    const Gd22CollisionFrameOutput& lastCollisionOutput() const noexcept {
        return collision_.lastOutput();
    }
    const Gd22PlayerMotionFrameOutput& lastPlayerOutput() const noexcept {
        return player_.lastOutput();
    }
    const gd22081::abi::Gd22081TimeWarpResult& lastTimewarpResult() const noexcept {
        return timewarp_.lastResult();
    }
    bool lastSpawnStepValid() const noexcept { return spawn_.lastStepValid(); }

private:
    // Must outlive collision_: the adapter stores a reference to this vector.
    std::vector<ActivationRecord> activationRecords_;
    Gd22SpawnTriggerPhaseAdapter spawn_;
    Gd22081TimeWarpPhaseAdapter timewarp_;
    Gd22CollisionPhaseAdapter collision_{activationRecords_};
    Gd22PlayerMotionPhaseAdapter player_;
    bool bound_{false};
};

} // namespace falkana::gameplay
