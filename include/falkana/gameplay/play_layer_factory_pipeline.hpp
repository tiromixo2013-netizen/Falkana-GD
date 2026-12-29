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
    std::function<std::optional<PlayLayerFactoryCreatedObject>(
        const GameObjectFactoryPlan&, std::uint64_t logicalHandle)> instantiate;
    // Called if logical registration rejects an already-created presentation.
    // The adapter must detach its visual and erase the logical->visual mapping.
    std::function<void(std::uint64_t logicalHandle)> discardVisual;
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
