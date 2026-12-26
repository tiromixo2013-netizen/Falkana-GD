#include "falkana/gameplay/game_object_rect.hpp"

#include <cmath>
#include <utility>

namespace falkana::gameplay {

Aabb GameObjectRectPort::getObjectRect(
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

    return {
        {center.x - halfWidth, center.y - halfHeight},
        {center.x + halfWidth, center.y + halfHeight}
    };
}

} // namespace falkana::gameplay
