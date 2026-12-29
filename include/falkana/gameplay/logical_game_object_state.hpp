#pragma once

#include "falkana/gameplay/game_object_factory_plan.hpp"

#include <cstdint>
#include <optional>
#include <vector>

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
    // Recovered GameObject +0x384 identity used by the section index.
    std::optional<std::uint32_t> sectionObjectId;
    float maximumXCandidate{};
};

[[nodiscard]] inline LogicalGameObjectState* findLogicalGameObject(
    std::vector<LogicalGameObjectState>& objects, std::uint64_t handle) noexcept {
    for (auto& object : objects) {
        if (object.handle == handle) return &object;
    }
    return nullptr;
}

[[nodiscard]] inline const LogicalGameObjectState* findLogicalGameObject(
    const std::vector<LogicalGameObjectState>& objects,
    std::uint64_t handle) noexcept {
    for (const auto& object : objects) {
        if (object.handle == handle) return &object;
    }
    return nullptr;
}

} // namespace falkana::gameplay
