#pragma once

#include "falkana/gameplay/physics.hpp"

namespace falkana::gameplay {

// Engine-independent inputs for GameObject::getObjectRect(float,float).
// Flags remain raw semantic gates until the full GameObject layout is mapped.
struct GameObjectRect {
    Vec2 origin{};
    Vec2 size{};

    [[nodiscard]] Aabb normalizedBounds() const noexcept;
};

struct GameObjectRectInputs {
    float baseWidth{};
    float baseHeight{};
    float scaleX{1.0f};
    float scaleY{1.0f};
    float widthMultiplier{1.0f};
    float heightMultiplier{1.0f};
    Vec2 position{};
    Vec2 boxOffset{};
    bool absoluteScaleMode{}; // raw GameObject byte +0x355
    bool swapDimensions{}; // raw GameObject byte +0x378
};

class GameObjectRectPort {
public:
    // Port of GameObject::getObjectRect(float,float), ELF VA 0x00647E88.
    static GameObjectRect getObjectRect(const GameObjectRectInputs&) noexcept;
};

} // namespace falkana::gameplay
