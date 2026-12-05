#pragma once

#include "Gd22ObbProjection.h"

#include <cmath>

namespace falkana::gameplay {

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

inline bool gd22ObbRectFiniteAndValid(const Gd22ObbRect& r) noexcept {
    return std::isfinite(r.x) && std::isfinite(r.y) &&
           std::isfinite(r.width) && std::isfinite(r.height) &&
           r.width >= 0.0F && r.height >= 0.0F;
}

// Strict separation retains touching edges for the exact SAT pass.
inline bool gd22ObbAabbMayOverlap(
    const Gd22ObbRect& a, const Gd22ObbRect& b) noexcept {
    if (!gd22ObbRectFiniteAndValid(a) || !gd22ObbRectFiniteAndValid(b))
        return false;
    return !(a.x > b.x + b.width || a.x + a.width < b.x ||
             a.y > b.y + b.height || a.y + a.height < b.y);
}

// Candidate predicate only; live RobTop cache lifecycle/response ordering is separate.
inline bool gd22ObbCachedShapesOverlap(
    const Gd22ObbCachedShape& a, const Gd22ObbCachedShape& b) noexcept {
    if (!gd22ObbAabbMayOverlap(a.bounds, b.bounds))
        return false;
    return gd22ObbOverlaps(
        a.geometry.projectionFrame, a.geometry.rawCorners,
        b.geometry.projectionFrame, b.geometry.rawCorners);
}

} // namespace falkana::gameplay
