#pragma once

#include "falkana/gameplay/game_object_factory_plan.hpp"
#include "falkana/gameplay/play_layer_object_registration.hpp"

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

// Returned by the engine adapter after it has instantiated the logical object.
// The adapter may create Axmol nodes here, but must not expose Cocos types or ABI.
struct PlayLayerFactoryCreatedObject {
    PlayLayerObjectRegistrationInput registration{};
};

struct PlayLayerFactoryCallbacks {
    // Constructs the runtime object from the verified, engine-neutral plan.
    // Return nullopt when the factory key/resource cannot be instantiated.
    std::function<std::optional<PlayLayerFactoryCreatedObject>(
        const GameObjectFactoryPlan&)> instantiate;
};

struct PlayLayerFactoryResult {
    PlayLayerFactoryResultStatus status{PlayLayerFactoryResultStatus::missingObjectId};
    GameObjectFactoryPlan plan{};
};

// The single hand-off from serialized level record -> logical factory plan ->
// runtime instantiation -> PlayLayer registration. No engine ABI crosses this API.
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
