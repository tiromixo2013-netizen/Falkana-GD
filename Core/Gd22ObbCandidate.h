#pragma once

#include "Gd22ObbProjection.h"

namespace falkana::gameplay {

// A cached shape contains the original OBB projection data plus the AABB used
// for broad-phase rejection. Rebuild it whenever the source transform/size changes.
struct Gd22ObbCachedShape {
    Gd22ObbGeometry geometry{};
    Gd22ObbRect bounds{};
};

inline Gd22ObbCachedShape gd22ObbBuildCachedShape(
    Gd22ObbPoint center, float width, float height, float angle) noexcept {
    Gd22ObbCachedShape result{};
    result.geometry = gd22ObbBuildGeometry(center, width, height, angle);
    result.bounds = gd22ObbGetBoundingRect(result.geometry.rawCorners);
    return result;
}

// Strict AABB separation: touching edges are retained for the exact SAT pass.
inline bool gd22ObbAabbMayOverlap(
    const Gd22ObbRect& a, const Gd22ObbRect& b) noexcept {
    if (a.width < 0.0F || a.height < 0.0F ||
        b.width < 0.0F || b.height < 0.0F) {
        return false;
    }
    return !(a.x > b.x + b.width || a.x + a.width < b.x ||
             a.y > b.y + b.height || a.y + a.height < b.y);
}

// Broad-phase first, then the two directional OBB projection tests.
// This is a candidate predicate only; it does not implement RobTop's
// GameObject dirty/cache lifecycle or collision response ordering.
inline bool gd22ObbCachedShapesOverlap(
    const Gd22ObbCachedShape& a, const Gd22ObbCachedShape& b) noexcept {
    if (!gd22ObbAabbMayOverlap(a.bounds, b.bounds)) {
        return false;
    }
    return gd22ObbOverlaps(
        a.geometry.projectionFrame, a.geometry.rawCorners,
        b.geometry.projectionFrame, b.geometry.rawCorners);
}

} // namespace falkana::gameplay
