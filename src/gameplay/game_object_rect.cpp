#include "falkana/gameplay/game_object_rect.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace falkana::gameplay {

Aabb GameObjectRect::normalizedBounds() const noexcept {
    const float x2 = origin.x + size.x;
    const float y2 = origin.y + size.y;
    return {{std::min(origin.x, x2), std::min(origin.y, y2)},
            {std::max(origin.x, x2), std::max(origin.y, y2)}};
}

GameObjectRect GameObjectRectPort::getObjectRect(
    const GameObjectRectInputs& input) noexcept {
    float width{};
    float height{};

    if (input.absoluteScaleMode) {
        width = std::fabs(input.scaleX) * input.baseWidth;
        height = std::fabs(input.scaleY) * input.baseHeight;
    } else {
        width = input.baseWidth * input.scaleX;
        height = input.baseHeight * input.scaleY;
    }

    width *= input.widthMultiplier;
    height *= input.heightMultiplier;

    if (input.swapDimensions)
        std::swap(width, height);

    const Vec2 center{
        input.position.x + input.boxOffset.x,
        input.position.y + input.boxOffset.y
    };
    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;

    return {{center.x - halfWidth, center.y - halfHeight}, {width, height}};
}

} // namespace falkana::gameplay
