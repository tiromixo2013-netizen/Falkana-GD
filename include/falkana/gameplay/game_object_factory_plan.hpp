#pragma once

#include "falkana/gameplay/game_object_color_setup.hpp"
#include "falkana/gameplay/game_object_factory_transform.hpp"

#include <string_view>

namespace falkana::gameplay {

// One engine-neutral description of the logical work performed by
// GameObject::objectFromVector before sprite/frame construction.
enum class GameObjectFactoryPlanStatus {
    ready,
    missingObjectId,
    filteredHighDetail
};

struct GameObjectFactoryPlan {
    GameObjectFactoryPlanStatus status{GameObjectFactoryPlanStatus::missingObjectId};
    GameObjectRecordCommonFields fields{};
    int serializedObjectId{};
    int factoryKey{};
    GameObjectFactoryTransform transform{};
    GameObjectColorSetupPlan colors{};
};

// param4 is the original opaque factory mode flag. Color-target booleans
// represent whether the original main/detail GJSpriteColor targets exist.
// No Cocos/Axmol objects are created here.
[[nodiscard]] GameObjectFactoryPlan planGameObjectFromRecord(
    std::string_view serializedRecord,
    const std::array<int, 8>& selectorLookup,
    bool param4,
    bool hasBaseColorTarget,
    bool hasDetailColorTarget);

} // namespace falkana::gameplay
