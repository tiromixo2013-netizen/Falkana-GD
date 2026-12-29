#pragma once

#include "falkana/gameplay/game_object_factory_plan.hpp"
#include "falkana/gameplay/play_layer_object_registration.hpp"

#include <cstdint>
#include <functional>
#include <optional>
#include <string_view>

namespace falkana::gameplay {

enum class PlayLayerFactoryResultStatus {
    missingObjectId,
    filteredHighDetail,
    instantiationFailed,
    registered
};

struct PlayLayerFactoryCreatedObject {
    PlayLayerObjectRegistrationInput registration{};
};

struct PlayLayerFactoryCallbacks {
    // The stable handle is allocated by the engine-neutral PlayLayer registry
    // and supplied before visuals are created. Adapters must not derive it from
    // a Sprite/Node address or replace it with a renderer identity.
    std::function<std::optional<PlayLayerFactoryCreatedObject>(
        const GameObjectFactoryPlan&, std::uint64_t logicalHandle)> instantiate;
};

struct PlayLayerFactoryResult {
    PlayLayerFactoryResultStatus status{PlayLayerFactoryResultStatus::missingObjectId};
    GameObjectFactoryPlan plan{};
    std::uint64_t logicalHandle{};
};

[[nodiscard]] PlayLayerFactoryResult createAndRegisterPlayLayerObject(
    std::string_view serializedRecord,
    const std::array<int, 8>& selectorLookup,
    bool param4,
    bool hasBaseColorTarget,
    bool hasDetailColorTarget,
    const PlayLayerFactoryCallbacks& factory,
    PlayLayerObjectRegistryState& registry,
    const PlayLayerObjectRegistrationCallbacks& registration);

} // namespace falkana::gameplay
