#pragma once

#include "falkana/gameplay/game_object_factory_plan.hpp"

#include <cstdint>

namespace falkana::gameplay {

// Engine-neutral, persistent logical state captured from the verified
// objectFromVector factory plan. It deliberately contains no Axmol node,
// texture, renderer pointer, or engine ABI value.
struct LogicalGameObjectState {
    std::uint64_t handle{};
    int serializedObjectId{};
    int factoryKey{};
    GameObjectRecordCommonFields serializedFields{};
    GameObjectFactoryTransform transform{};
    GameObjectColorSetupPlan colors{};
};

} // namespace falkana::gameplay
