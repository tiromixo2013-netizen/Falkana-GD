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

// Direct scalar translation of OBB2D::calculateWithCenter()
// (ELF 0x58d670, 460 bytes). Preserve the original operation sequence:
// cosf/sinf, axis scaling by half extents, then component-wise +/-.
inline std::array<Gd22ObbPoint, 4> gd22ObbCalculateCorners(
    Gd22ObbPoint center, float width, float height, float angle) noexcept {
    const float cosine = ::cosf(angle);
    const float sine = ::sinf(angle);
    const float halfWidth = width * 0.5F;
    const float halfHeight = height * 0.5F;

    const Gd22ObbPoint widthAxis{cosine, sine};
    const Gd22ObbPoint heightAxis{-sine, cosine};
    const Gd22ObbPoint u{widthAxis.x * halfWidth, widthAxis.y * halfWidth};
    const Gd22ObbPoint v{heightAxis.x * halfHeight, heightAxis.y * halfHeight};

    const Gd22ObbPoint c0a{center.x - u.x, center.y - u.y};
    const Gd22ObbPoint c1a{center.x + u.x, center.y + u.y};
    const Gd22ObbPoint c2a{center.x + u.x, center.y + u.y};
    const Gd22ObbPoint c3a{center.x - u.x, center.y - u.y};

    return {{
        {c0a.x - v.x, c0a.y - v.y},
        {c1a.x - v.x, c1a.y - v.y},
        {c2a.x + v.x, c2a.y + v.y},
        {c3a.x + v.x, c3a.y + v.y}
    }};
}

// Direct finite-coordinate translation of OBB2D::orderCorners()
// (ELF 0x58d44c, 548 bytes). Input must retain calculateWithCenter's
// corner winding: bottom-left, bottom-right, top-right, top-left. Output is:
// top-left, top-right, bottom-right, bottom-left. The two selection passes
// retain the original tie-breaks on X. NaN flag parity is not claimed here.
inline std::array<Gd22ObbPoint, 4> gd22ObbOrderCorners(
    const std::array<Gd22ObbPoint, 4>& corners) noexcept {
    Gd22ObbPoint topMax = corners[0];
    Gd22ObbPoint topSecond = corners[0];
    for (const auto& point : corners) {
        if (point.y > topMax.y) {
            topSecond = topMax;
            topMax = point;
        } else if (point.y > topSecond.y) {
            topSecond = point;
        } else if (point.y == topSecond.y && point.x < topSecond.x) {
            topSecond = point;
        }
    }

    Gd22ObbPoint bottomMin = corners[0];
    Gd22ObbPoint bottomSecond = corners[0];
    for (const auto& point : corners) {
        if (point.y < bottomMin.y) {
            bottomSecond = bottomMin;
            bottomMin = point;
        } else if (point.y < bottomSecond.y) {
            bottomSecond = point;
        } else if (point.y == bottomSecond.y && point.x > bottomSecond.x) {
            bottomSecond = point;
        }
    }

    const bool topMaxIsLeft = !(topMax.x > topSecond.x);
    const bool bottomMinIsAboveSecond = bottomMin.y > bottomSecond.y;
    return {{
        topMaxIsLeft ? topMax : topSecond,
        topMaxIsLeft ? topSecond : topMax,
        bottomMinIsAboveSecond ? bottomMin : bottomSecond,
        bottomMinIsAboveSecond ? bottomSecond : bottomMin
    }};
}

struct Gd22ObbRect {
    float x = 0.0F;
    float y = 0.0F;
    float width = 0.0F;
    float height = 0.0F;
};

// Direct finite-coordinate translation of OBB2D::getBoundingRect()
// (ELF 0x58dc94, 256 bytes). Preserve the original zero-initialized
// extrema and zero-sentinel min updates; this is not normalized to std::min/max.
inline Gd22ObbRect gd22ObbGetBoundingRect(
    const std::array<Gd22ObbPoint, 4>& corners) noexcept {
    float maxX = 0.0F;
    float minX = 0.0F;
    float maxY = 0.0F;
    float minY = 0.0F;

    for (const auto& point : corners) {
        if (point.x > maxX) {
            maxX = point.x;
        }
        if (point.x < minX || minX == 0.0F) {
            minX = point.x;
        }
        if (point.y > maxY) {
            maxY = point.y;
        }
        if (point.y < minY || minY == 0.0F) {
            minY = point.y;
        }
    }

    return {minX, minY, maxX - minX, maxY - minY};
}

struct Gd22ObbGeometry {
    std::array<Gd22ObbPoint, 4> rawCorners{};
    std::array<Gd22ObbPoint, 4> orderedCorners{};
    Gd22ObbProjectionFrame projectionFrame{};
};

// Combined calculateWithCenter sequence: construct raw corners, compute the
// projection axes/bases from those raw corners, then write ordered corners.
inline Gd22ObbGeometry gd22ObbBuildGeometry(
    Gd22ObbPoint center, float width, float height, float angle) noexcept {
    Gd22ObbGeometry geometry{};
    geometry.rawCorners = gd22ObbCalculateCorners(center, width, height, angle);
    geometry.projectionFrame = gd22ObbComputeAxes(geometry.rawCorners);
    geometry.orderedCorners = gd22ObbOrderCorners(geometry.rawCorners);
    return geometry;
}

inline bool gd22ObbOverlapsOneWay(
    const Gd22ObbProjectionFrame& receiver,
    const std::array<Gd22ObbPoint, 4>& otherCorners) noexcept {
    for (const auto& axis : receiver.axes) {
        double minProjection = 0.0;
        double maxProjection = 0.0;
        for (std::size_t i = 0; i != otherCorners.size(); ++i) {
            const float yProduct = axis.y * otherCorners[i].y;
            const float projected =
                std::fma(axis.x, otherCorners[i].x, yProduct);
            const double value = static_cast<double>(projected);
            if (i == 0) {
                minProjection = value;
                maxProjection = value;
            } else {
                if (value < minProjection) minProjection = value;
                if (value > maxProjection) maxProjection = value;
            }
        }

        // The original stores the projection of corner[0] and compares
        // against [base, base + 1.0] in double precision. Strict separation
        // means touching edges remain overlapping.
        const double upper = axis.projectionBase + 1.0;
        if (minProjection > upper || maxProjection < axis.projectionBase) {
            return false;
        }
    }
    return true;
}

inline bool gd22ObbOverlaps(
    const Gd22ObbProjectionFrame& firstFrame,
    const std::array<Gd22ObbPoint, 4>& firstCorners,
    const Gd22ObbProjectionFrame& secondFrame,
    const std::array<Gd22ObbPoint, 4>& secondCorners) noexcept {
    return gd22ObbOverlapsOneWay(firstFrame, secondCorners) &&
           gd22ObbOverlapsOneWay(secondFrame, firstCorners);
}

} // namespace falkana::gameplay
