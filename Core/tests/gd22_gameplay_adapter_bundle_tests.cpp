#include "Gd22GameplayAdapterBundle.h"

#include <cstddef>

int main() {
    using namespace falkana;
    using Bundle = gameplay::Gd22GameplayAdapterBundle;
    using Pipeline = core::Gd22SimulationPipeline;

    Bundle bundle;
    Pipeline::PhaseCallbacks callbacks{};
    bool preservedPhaseRan = false;
    callbacks[static_cast<std::size_t>(core::Gd22Phase::EffectsPreCollision)] =
        [&](const core::Gd22PhaseContext&) { preservedPhaseRan = true; };

    Bundle::Providers providers;
    providers.spawnInput = [](const auto&, auto&) { return false; };
    providers.spawnOutput = [](const auto&, const auto&) { return false; };
    providers.timewarpInput = [](const auto&, auto&, float&) { return false; };
    providers.timewarpOutput = [](const auto&, const auto&) { return false; };
    providers.collisionInput = [](const auto&, auto&) { return false; };
    providers.collisionOutput = [](const auto&, const auto&) { return false; };
    providers.playerInput = [](const auto&, auto&) { return false; };
    providers.playerOutput = [](const auto&, const auto&) { return false; };

    if (!bundle.bind(callbacks, providers) || !bundle.isBound()) return 1;
    if (Pipeline::hasAllCallbacks(callbacks)) return 2;
    if (!callbacks[static_cast<std::size_t>(core::Gd22Phase::SpawnTriggers)] ||
        !callbacks[static_cast<std::size_t>(core::Gd22Phase::TimeModifications)] ||
        !callbacks[static_cast<std::size_t>(core::Gd22Phase::CommandsAndCollisionReset)] ||
        !callbacks[static_cast<std::size_t>(core::Gd22Phase::VelocitySamplingAndEffectTimers)] ||
        !callbacks[static_cast<std::size_t>(core::Gd22Phase::PlayerInternalAndUpdate)] ||
        !callbacks[static_cast<std::size_t>(core::Gd22Phase::CollisionChecksAndSpecialUpdates)])
        return 3;

    const auto preserved = callbacks[static_cast<std::size_t>(core::Gd22Phase::EffectsPreCollision)];
    preserved(core::Gd22PhaseContext{core::Gd22Phase::EffectsPreCollision});
    if (!preservedPhaseRan) return 4;

    Bundle::Providers incomplete;
    Pipeline::PhaseCallbacks untouched{};
    if (bundle.bind(untouched, incomplete)) return 5;
    if (Pipeline::hasAllCallbacks(untouched)) return 6;
    return 0;
}
