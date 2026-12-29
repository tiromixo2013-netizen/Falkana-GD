#pragma once

#include "falkana/gameplay/game_object_factory_plan.hpp"

#include <axmol/2d/Sprite.h>
#include <axmol/scene/Node.h>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

namespace falkana::axmol_adapter {

using GameObjectAssetResolver =
    std::function<std::optional<std::string>(int factoryKey)>;

// Explicit presentation mapping. The logical handle is allocated by the
// gameplay registry; the Sprite pointer is only a borrowed visual reference.
class GameObjectVisualRegistry {
public:
    [[nodiscard]] bool bind(std::uint64_t logicalHandle, ax::Sprite* sprite) {
        if (logicalHandle == 0 || !sprite) return false;
        return visuals_.emplace(logicalHandle, sprite).second;
    }

    [[nodiscard]] ax::Sprite* resolve(std::uint64_t logicalHandle) const noexcept {
        const auto found = visuals_.find(logicalHandle);
        return found == visuals_.end() ? nullptr : found->second;
    }

    // Call on the scene thread while the parent scene is alive. The registry
    // stores borrowed pointers, so external destruction must remove the entry
    // before the Sprite is released.
    [[nodiscard]] bool remove(std::uint64_t logicalHandle, bool cleanup = true) {
        const auto found = visuals_.find(logicalHandle);
        if (found == visuals_.end()) return false;
        auto* sprite = found->second;
        visuals_.erase(found);
        if (sprite && sprite->getParent())
            sprite->removeFromParentAndCleanup(cleanup);
        return true;
    }

    void clear(bool cleanup = true) {
        auto oldVisuals = std::move(visuals_);
        visuals_.clear();
        for (const auto& entry : oldVisuals) {
            auto* sprite = entry.second;
            if (sprite && sprite->getParent())
                sprite->removeFromParentAndCleanup(cleanup);
        }
    }

private:
    std::unordered_map<std::uint64_t, ax::Sprite*> visuals_;
};

struct CreatedGameObjectVisual {
    ax::Sprite* sprite{};           // borrowed; parent owns scene lifetime
    std::uint64_t logicalHandle{};  // independent from the Sprite address
};

[[nodiscard]] CreatedGameObjectVisual createGameObjectVisual(
    ax::Node& parent,
    std::uint64_t logicalHandle,
    const gameplay::GameObjectFactoryPlan& plan,
    const GameObjectAssetResolver& resolveAsset,
    GameObjectVisualRegistry& visuals);

} // namespace falkana::axmol_adapter
