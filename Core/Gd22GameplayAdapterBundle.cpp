#include "Gd22GameplayAdapterBundle.h"

#include <stdexcept>
#include <utility>

namespace falkana::gameplay {

bool Gd22GameplayAdapterBundle::bind(
    core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
    Providers providers) {
    // Validate the entire provider set before mutating the callback table.
    if (!providers.spawnInput || !providers.spawnOutput ||
        !providers.timewarpInput || !providers.timewarpOutput ||
        !providers.collisionInput || !providers.collisionOutput ||
        !providers.playerInput || !providers.playerOutput ||
        !providers.currentTimewarp)
        return false;

    auto next = callbacks;
    if (!spawn_.bind(next, std::move(providers.spawnInput),
                     std::move(providers.spawnOutput)) ||
        !timewarp_.bind(next, std::move(providers.timewarpInput),
                        std::move(providers.timewarpOutput)) ||
        !collision_.bind(next, std::move(providers.collisionInput),
                         std::move(providers.collisionOutput)) ||
        !player_.bind(next, std::move(providers.playerInput),
                      std::move(providers.playerOutput)))
        return false;

    const auto wrap = [](core::Gd22SimulationPipeline::Callback callback,
                         std::function<bool()> valid,
                         const char* failure) {
        return core::Gd22SimulationPipeline::Callback(
            [callback = std::move(callback), valid = std::move(valid), failure]
            (const core::Gd22PhaseContext& context) {
                callback(context);
                if (!valid())
                    throw std::runtime_error(failure);
            });
    };

    const auto phase = [](core::Gd22Phase value) {
        return static_cast<std::size_t>(value);
    };
    next[phase(core::Gd22Phase::SpawnTriggers)] = wrap(
        std::move(next[phase(core::Gd22Phase::SpawnTriggers)]),
        [this] { return spawn_.lastStepValid(); },
        "GD spawn-trigger phase provider failed");
    next[phase(core::Gd22Phase::TimeModifications)] = wrap(
        std::move(next[phase(core::Gd22Phase::TimeModifications)]),
        [this] { return timewarp_.lastStepValid(); },
        "GD timewarp phase provider failed");
    next[phase(core::Gd22Phase::CommandsAndCollisionReset)] = wrap(
        std::move(next[phase(core::Gd22Phase::CommandsAndCollisionReset)]),
        [this] { return collision_.lastStepValid(); },
        "GD collision reset phase failed");
    next[phase(core::Gd22Phase::VelocitySamplingAndEffectTimers)] = wrap(
        std::move(next[phase(core::Gd22Phase::VelocitySamplingAndEffectTimers)]),
        [this] { return player_.lastSampleValid(); },
        "GD player sampling phase provider failed");
    next[phase(core::Gd22Phase::PlayerInternalAndUpdate)] = wrap(
        std::move(next[phase(core::Gd22Phase::PlayerInternalAndUpdate)]),
        [this] { return player_.lastUpdateValid(); },
        "GD player update phase provider failed");
    next[phase(core::Gd22Phase::CollisionChecksAndSpecialUpdates)] = wrap(
        std::move(next[phase(core::Gd22Phase::CollisionChecksAndSpecialUpdates)]),
        [this] { return collision_.lastStepValid(); },
        "GD collision phase provider failed");

    callbacks = std::move(next);
    bound_ = true;
    return true;
}

} // namespace falkana::gameplay
