#pragma once

#include "Gd22StepPlan.h"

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

struct Gd22PhaseContext {
    Gd22Phase phase{};
    std::size_t phaseIndex{0};
    int stepIndex{0};
    int stepCount{1};
    double physicsDelta{0.0};
    double physicsSecond{0.0};
    double warpedPhysicsDelta{0.0};
    std::size_t segmentIndex{0};
};

struct Gd22RunResult {
    std::size_t physicsSteps{0};
    std::size_t segments{0};
    double reprocessedSeconds{0.0};
};

class Gd22SimulationPipeline final {
public:
    using Callback = std::function<void(const Gd22PhaseContext&)>;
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

    // True only when every phase has an implementation. The permissive run()
    // remains useful for isolated tests; production gameplay must use runComplete().
    static bool hasAllCallbacks(const PhaseCallbacks& callbacks) noexcept;

    // Refuses to execute an incomplete simulation. This prevents a renderer or
    // host from mistaking a partially wired phase list for a playable engine.
    static void runComplete(const Gd22StepPlan& plan, const PhaseCallbacks& callbacks);

    // Runs the ordered phase sequence while allowing absent callbacks (test-only).
    static void run(const Gd22StepPlan& plan, const PhaseCallbacks& callbacks);

    // Mirrors GDP's mid-frame timewarp transition: finish the current step's
    // post-collision phases, then re-plan only the unconsumed substep time.
    static Gd22RunResult runCompleteAdaptive(double modifiedFrameDelta,
                                             double initialTimewarp,
                                             const std::function<double()>& currentTimewarp,
                                             const PhaseCallbacks& callbacks);

    static Gd22RunResult runAdaptive(double modifiedFrameDelta,
                                    double initialTimewarp,
                                    const std::function<double()>& currentTimewarp,
                                    const PhaseCallbacks& callbacks);
};

} // namespace falkana::core
