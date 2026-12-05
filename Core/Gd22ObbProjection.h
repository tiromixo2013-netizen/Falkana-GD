#pragma once

#include <array>
#include <cstddef>
#include <cmath>

namespace falkana::gameplay {

struct Gd22ObbPoint {
    float x = 0.0F;
    float y = 0.0F;
};

struct Gd22ObbAxis {
    float x = 0.0F;
    float y = 0.0F;
    double projectionBase = 0.0;
};

struct Gd22ObbProjectionFrame {
    // Axis order and projection bases match OBB2D receiver offsets:
    // axis0 at +380, axis1 at +388, doubles at +416 and +424.
    std::array<Gd22ObbAxis, 2> axes{};
};

// Direct scalar translation of OBB2D::computeAxes (ELF 0x58d340, 268 bytes).
// The original divides each edge by its squared length (not its length), then
// stores dot(axis, firstCorner) as double. Keep the float/FMA sequence.
inline Gd22ObbProjectionFrame gd22ObbComputeAxes(
    const std::array<Gd22ObbPoint, 4>& corners) noexcept {
    Gd22ObbProjectionFrame result{};
    const Gd22ObbPoint edges[2] = {
        {corners[1].x - corners[0].x, corners[1].y - corners[0].y},
        {corners[3].x - corners[0].x, corners[3].y - corners[0].y}
    };

    for (std::size_t i = 0; i != 2; ++i) {
        const float ySquared = edges[i].y * edges[i].y;
        const float lengthSquared =
            std::fma(edges[i].x, edges[i].x, ySquared);
        const float reciprocal = 1.0F / lengthSquared;
        const float axisX = edges[i].x * reciprocal;
        const float axisY = edges[i].y * reciprocal;

        result.axes[i].x = axisX;
        result.axes[i].y = axisY;
        const float yProduct = corners[0].y * axisY;
        const float projection = std::fma(corners[0].x, axisX, yProduct);
        result.axes[i].projectionBase = static_cast<double>(projection);
    }
    return result;
}

} // namespace falkana::gameplay
