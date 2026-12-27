#pragma once

#include "falkana/gameplay/game_object_record.hpp"

#include <array>
#include <vector>

namespace falkana::gameplay {

enum class GameObjectColorTarget {
    base,
    detail
};

struct GameObjectColorIdAssignment {
    GameObjectColorTarget target{};
    int colorId{};
    bool fromLegacySelector{};
};

struct GameObjectColorSetupPlan {
    std::vector<GameObjectColorIdAssignment> assignments;
};

// Reconstructs the color-ID branch at the end of Android64
// GameObject::objectFromVector. selectorLookup is the eight-int table exported
// from DAT_00fc3680. Target-presence flags model the two GJSpriteColor pointers.
[[nodiscard]] GameObjectColorSetupPlan planGameObjectColorSetup(
    const GameObjectRecordCommonFields& fields,
    const std::array<int, 8>& selectorLookup,
    bool hasBaseColorTarget,
    bool hasDetailColorTarget);

} // namespace falkana::gameplay
