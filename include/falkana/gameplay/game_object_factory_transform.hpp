#pragma once

#include "falkana/gameplay/game_object_record.hpp"

namespace falkana::gameplay {

// Position values after the original Android64 objectFromVector fallback and
// NaN handling. This is data-only; it does not construct engine scene nodes.
struct GameObjectFactoryTransform {
    float x{};
    float y{};
    bool flipX{};
    bool flipY{};
    float rotation{};
};

inline constexpr float kGameObjectFactoryDefaultY = 90.0F;
inline constexpr float kGameObjectFactoryYOffset = 0.0F;

[[nodiscard]] GameObjectFactoryTransform resolveGameObjectFactoryTransform(
    const GameObjectRecordCommonFields& fields) noexcept;

} // namespace falkana::gameplay
