#pragma once

#include "falkana/gameplay/game_object_factory_plan.hpp"

#include <axmol/2d/Sprite.h>
#include <axmol/scene/Node.h>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace falkana::axmol_adapter {

// Resolves a recovered GD factory key to an asset path. This mapping must be
// populated from the original ObjectToolbox frame inventory; no guessed names.
using GameObjectAssetResolver =
    std::function<std::optional<std::string>(int factoryKey)>;

struct CreatedGameObjectVisual {
    ax::Sprite* sprite{};           // borrowed; parent owns scene lifetime
    std::uint64_t opaqueHandle{};   // identity token only, never a Cocos ABI
};

// Creates and attaches the Axmol presentation node for a factory plan.
// This is deliberately a visual adapter, not a substitute for GameObject's
// gameplay state, collision shape, trigger behavior, or virtual methods.
[[nodiscard]] CreatedGameObjectVisual createGameObjectVisual(
    ax::Node& parent,
    const gameplay::GameObjectFactoryPlan& plan,
    const GameObjectAssetResolver& resolveAsset);

} // namespace falkana::axmol_adapter
