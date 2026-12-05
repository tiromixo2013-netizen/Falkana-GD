#pragma once

#include "GdLevelObjectStream.h"

namespace falkana::gameplay {

// Immutable, engine-independent transform extracted from the verified GD
// object stream fields currently consumed by the Axmol renderer.
// Unknown properties are deliberately ignored rather than guessed.
struct GdRenderObjectTransform final {
    float x{0.0f};
    float y{0.0f};
    float rotation{0.0f};
    float scale{0.0f};
    int z{0};
    bool flipX{false};
    bool flipY{false};
    bool hasRotation{false};
    bool hasScale{false};
    bool valid{false};

    static GdRenderObjectTransform fromObject(
        const GdLevelObject& object,
        double worldX,
        double worldY,
        double worldToView,
        double viewYOffset) noexcept {
        GdRenderObjectTransform result;
        if (!object.objectId())
            return result;

        result.x = static_cast<float>(worldX * worldToView);
        result.y = static_cast<float>(worldY * worldToView + viewYOffset);
        result.flipX = object.integer(4).value_or(0) != 0;
        result.flipY = object.integer(5).value_or(0) != 0;
        if (const auto rotationValue = object.number(6)) {
            result.rotation = static_cast<float>(*rotationValue);
            result.hasRotation = true;
        }
        if (const auto scaleValue = object.number(32)) {
            result.scale = static_cast<float>(*scaleValue * worldToView);
            result.hasScale = true;
        }
        result.z = object.integer(25).value_or(object.integer(24).value_or(0));
        result.valid = true;
        return result;
    }
};

} // namespace falkana::gameplay
