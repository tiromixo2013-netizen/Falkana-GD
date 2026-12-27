#include "falkana/gameplay/game_object_factory_transform.hpp"

#include <cmath>

namespace falkana::gameplay {

GameObjectFactoryTransform resolveGameObjectFactoryTransform(
    const GameObjectRecordCommonFields& fields) noexcept {
    GameObjectFactoryTransform result;
    result.x = fields.x.value_or(0.0F);
    result.y = fields.y
        ? *fields.y + kGameObjectFactoryYOffset
        : kGameObjectFactoryDefaultY;
    result.flipX = fields.flipX.value_or(false);
    result.flipY = fields.flipY.value_or(false);
    result.rotation = fields.rotation.value_or(0.0F);

    if (std::isnan(result.x))
        result.x = 0.0F;
    if (std::isnan(result.y))
        result.y = 0.0F;
    if (std::isnan(result.rotation))
        result.rotation = 0.0F;
    return result;
}

} // namespace falkana::gameplay
