#pragma once

#include "GdLevelObjectStream.h"

namespace falkana::gameplay {

// Camera-relative render transform. The active scene currently supplies a
// fixed camera origin; this contract makes the world-to-view offset explicit
// without pretending that dynamic GD camera triggers are implemented.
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
        double cameraLeft,
        double worldToView,
        double viewYOffset) noexcept {
        GdRenderObjectTransform result;
        if (!object.objectId() || worldToView <= 0.0)
            return result;

        result.x = static_cast<float>((worldX - cameraLeft) * worldToView);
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
