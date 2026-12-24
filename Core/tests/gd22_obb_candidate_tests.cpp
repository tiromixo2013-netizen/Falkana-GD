#include "Gd22ObbCandidate.h"

#include <cassert>
#include <cmath>
#include <limits>

int main() {
    using namespace falkana::gameplay;
    constexpr float halfPi = 1.57079632679489661923F;
    const auto a = gd22ObbBuildCachedShape({0.0F, 0.0F}, 4.0F, 2.0F, 0.0F);
    const auto overlap = gd22ObbBuildCachedShape({3.0F, 0.0F}, 4.0F, 2.0F, 0.0F);
    const auto separated = gd22ObbBuildCachedShape({8.0F, 0.0F}, 4.0F, 2.0F, 0.0F);
    const auto rotated = gd22ObbBuildCachedShape({0.0F, 1.0F}, 4.0F, 2.0F, halfPi);

    assert(gd22ObbAabbMayOverlap(a.bounds, overlap.bounds));
    assert(gd22ObbCachedShapesOverlap(a, overlap));
    assert(!gd22ObbAabbMayOverlap(a.bounds, separated.bounds));
    assert(!gd22ObbCachedShapesOverlap(a, separated));
    assert(gd22ObbAabbMayOverlap(a.bounds, rotated.bounds));
    assert(gd22ObbCachedShapesOverlap(a, rotated));

    const Gd22ObbRect touchingA{0.0F, 0.0F, 2.0F, 2.0F};
    const Gd22ObbRect touchingB{2.0F, 0.0F, 2.0F, 2.0F};
    assert(gd22ObbAabbMayOverlap(touchingA, touchingB));

    const Gd22ObbRect invalid{-1.0F, -1.0F, -2.0F, 1.0F};
    const Gd22ObbRect nanRect{0.0F, 0.0F, std::numeric_limits<float>::quiet_NaN(), 1.0F};
    const Gd22ObbRect infiniteRect{0.0F, 0.0F, 1.0F, std::numeric_limits<float>::infinity()};
    assert(!gd22ObbAabbMayOverlap(invalid, touchingA));
    assert(!gd22ObbAabbMayOverlap(nanRect, touchingA));
    assert(!gd22ObbAabbMayOverlap(infiniteRect, touchingA));

    const auto invalidShape = gd22ObbBuildCachedShape(
        {std::numeric_limits<float>::quiet_NaN(), 0.0F}, 4.0F, 2.0F, 0.0F);
    assert(!invalidShape.valid);
    assert(!gd22ObbCachedShapesOverlap(invalidShape, a));
    return 0;
}
