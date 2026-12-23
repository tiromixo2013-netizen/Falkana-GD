#include "Gd22GameplayAdapterBundle.h"

#include <utility>

namespace falkana::gameplay {

bool Gd22GameplayAdapterBundle::bind(
    core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
    Providers providers) {
    // Validate the entire provider set before mutating the callback table.
    if (!providers.spawnInput || !providers.spawnOutput ||
        !providers.timewarpInput || !providers.timewarpOutput ||
        !providers.collisionInput || !providers.collisionOutput ||
        !providers.playerInput || !providers.playerOutput)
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

    callbacks = std::move(next);
    bound_ = true;
    return true;
}

} // namespace falkana::gameplay
