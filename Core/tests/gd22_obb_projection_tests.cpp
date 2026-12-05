#include "Gd22ObbProjection.h"

#include <array>
#include <cassert>
#include <cmath>
#include <limits>

int main() {
    using namespace falkana::gameplay;

    {
        const std::array<Gd22ObbPoint, 4> corners{{
            {2.0F, 3.0F}, {6.0F, 3.0F}, {6.0F, 5.0F}, {2.0F, 5.0F}
        }};
        const auto frame = gd22ObbComputeAxes(corners);
        assert(frame.axes[0].x == 0.25F);
        assert(frame.axes[0].y == 0.0F);
        assert(frame.axes[0].projectionBase == 0.5);
        assert(frame.axes[1].x == 0.0F);
        assert(frame.axes[1].y == 0.5F);
        assert(frame.axes[1].projectionBase == 1.5);
    }

    {
        const std::array<Gd22ObbPoint, 4> corners{{
            {0.0F, 0.0F}, {3.0F, 4.0F}, {1.0F, 6.0F}, {-2.0F, 2.0F}
        }};
        const auto frame = gd22ObbComputeAxes(corners);
        assert(std::abs(frame.axes[0].x - 0.12F) < 1.0e-6F);
        assert(std::abs(frame.axes[0].y - 0.16F) < 1.0e-6F);
        assert(std::abs(frame.axes[1].x + 0.16F) < 1.0e-6F);
        assert(std::abs(frame.axes[1].y - 0.12F) < 1.0e-6F);
        assert(frame.axes[0].projectionBase == 0.0);
        assert(frame.axes[1].projectionBase == 0.0);
    }

    {
        // The original reciprocal path is not guarded against zero-length
        // edges; preserve its resulting non-finite axis values.
        const std::array<Gd22ObbPoint, 4> corners{{
            {1.0F, 1.0F}, {1.0F, 1.0F}, {2.0F, 2.0F}, {1.0F, 1.0F}
        }};
        const auto frame = gd22ObbComputeAxes(corners);
        assert(!std::isfinite(frame.axes[0].x));
        assert(!std::isfinite(frame.axes[0].y));
        assert(!std::isfinite(frame.axes[1].x));
        assert(!std::isfinite(frame.axes[1].y));
    }
    {
        const auto rectangle = [](float left, float bottom, float right, float top) {
            return std::array<Gd22ObbPoint, 4>{{
                {left, bottom}, {right, bottom}, {right, top}, {left, top}
            }};
        };
        const auto a = rectangle(0.0F, 0.0F, 4.0F, 2.0F);
        const auto overlap = rectangle(3.0F, 1.0F, 7.0F, 3.0F);
        const auto separated = rectangle(5.0F, 0.0F, 9.0F, 2.0F);
        const auto touching = rectangle(4.0F, 0.0F, 8.0F, 2.0F);
        const auto aFrame = gd22ObbComputeAxes(a);
        const auto overlapFrame = gd22ObbComputeAxes(overlap);
        const auto separatedFrame = gd22ObbComputeAxes(separated);
        const auto touchingFrame = gd22ObbComputeAxes(touching);

        assert(gd22ObbOverlapsOneWay(aFrame, overlap));
        assert(gd22ObbOverlaps(aFrame, a, overlapFrame, overlap));
        assert(!gd22ObbOverlapsOneWay(aFrame, separated));
        assert(!gd22ObbOverlaps(aFrame, a, separatedFrame, separated));
        // Strict separation checks preserve edge-touching as overlap.
        assert(gd22ObbOverlapsOneWay(aFrame, touching));
        assert(gd22ObbOverlaps(aFrame, a, touchingFrame, touching));
    }

    {
        const auto rotatedRectangle = [](float cx, float cy, float halfW, float halfH,
                                          float angle) {
            const float cs = std::cos(angle);
            const float sn = std::sin(angle);
            const Gd22ObbPoint u{halfW * cs, halfW * sn};
            const Gd22ObbPoint v{-halfH * sn, halfH * cs};
            return std::array<Gd22ObbPoint, 4>{{
                {cx - u.x - v.x, cy - u.y - v.y},
                {cx + u.x - v.x, cy + u.y - v.y},
                {cx + u.x + v.x, cy + u.y + v.y},
                {cx - u.x + v.x, cy - u.y + v.y}
            }};
        };
        constexpr float angle = 0.5235987755982988F; // 30 degrees
        const auto a = rotatedRectangle(0.0F, 0.0F, 2.0F, 1.0F, angle);
        const auto b = rotatedRectangle(1.0F, 0.0F, 2.0F, 1.0F, angle);
        const auto far = rotatedRectangle(8.0F, 0.0F, 2.0F, 1.0F, angle);
        const auto aFrame = gd22ObbComputeAxes(a);
        const auto bFrame = gd22ObbComputeAxes(b);
        const auto farFrame = gd22ObbComputeAxes(far);
        assert(gd22ObbOverlaps(aFrame, a, bFrame, b));
        assert(!gd22ObbOverlaps(aFrame, a, farFrame, far));
    }

    {
        const std::array<Gd22ObbPoint, 4> outer{{
            {-5.0F, -4.0F}, {5.0F, -4.0F}, {5.0F, 4.0F}, {-5.0F, 4.0F}
        }};
        const std::array<Gd22ObbPoint, 4> inner{{
            {-1.0F, -1.0F}, {1.0F, -1.0F}, {1.0F, 1.0F}, {-1.0F, 1.0F}
        }};
        const auto outerFrame = gd22ObbComputeAxes(outer);
        const auto innerFrame = gd22ObbComputeAxes(inner);
        assert(gd22ObbOverlaps(outerFrame, outer, innerFrame, inner));
        assert(gd22ObbOverlaps(innerFrame, inner, outerFrame, outer));
    }

    {
        // calculateWithCenter order: bottom-left, bottom-right, top-right, top-left.
        const std::array<Gd22ObbPoint, 4> raw{{
            {0.0F, 0.0F}, {10.0F, 0.0F}, {10.0F, 5.0F}, {0.0F, 5.0F}
        }};
        const auto ordered = gd22ObbOrderCorners(raw);
        assert(ordered[0].x == 0.0F && ordered[0].y == 5.0F);
        assert(ordered[1].x == 10.0F && ordered[1].y == 5.0F);
        assert(ordered[2].x == 10.0F && ordered[2].y == 0.0F);
        assert(ordered[3].x == 0.0F && ordered[3].y == 0.0F);
    }

    {
        // Equal-height pairs retain calculateWithCenter winding and X tie-breaks.
        const std::array<Gd22ObbPoint, 4> raw{{
            {-4.0F, -2.0F}, {4.0F, -2.0F}, {4.0F, 2.0F}, {-4.0F, 2.0F}
        }};
        const auto ordered = gd22ObbOrderCorners(raw);
        assert(ordered[0].x == -4.0F && ordered[0].y == 2.0F);
        assert(ordered[1].x == 4.0F && ordered[1].y == 2.0F);
        assert(ordered[2].x == 4.0F && ordered[2].y == -2.0F);
        assert(ordered[3].x == -4.0F && ordered[3].y == -2.0F);
    }

    {
        const auto axisAligned = gd22ObbCalculateCorners(
            {10.0F, 20.0F}, 4.0F, 2.0F, 0.0F);
        assert(axisAligned[0].x == 8.0F && axisAligned[0].y == 19.0F);
        assert(axisAligned[1].x == 12.0F && axisAligned[1].y == 19.0F);
        assert(axisAligned[2].x == 12.0F && axisAligned[2].y == 21.0F);
        assert(axisAligned[3].x == 8.0F && axisAligned[3].y == 21.0F);

        const float halfPi = 1.5707963267948966F;
        const auto rotated = gd22ObbCalculateCorners(
            {10.0F, 20.0F}, 4.0F, 2.0F, halfPi);
        assert(std::abs(rotated[0].x - 11.0F) < 1.0e-6F);
        assert(std::abs(rotated[0].y - 18.0F) < 1.0e-6F);
        assert(std::abs(rotated[2].x - 9.0F) < 1.0e-6F);
        assert(std::abs(rotated[2].y - 22.0F) < 1.0e-6F);
        const auto ordered = gd22ObbOrderCorners(rotated);
        assert(std::abs(ordered[0].x - 9.0F) < 1.0e-6F);
        assert(std::abs(ordered[0].y - 22.0F) < 1.0e-6F);
    }

    {
        const auto geometry = gd22ObbBuildGeometry(
            {10.0F, 20.0F}, 4.0F, 2.0F, 0.0F);
        assert(geometry.rawCorners[0].x == 8.0F);
        assert(geometry.rawCorners[0].y == 19.0F);
        assert(geometry.projectionFrame.axes[0].x == 0.25F);
        assert(geometry.projectionFrame.axes[1].y == 0.5F);
        assert(geometry.orderedCorners[0].x == 8.0F);
        assert(geometry.orderedCorners[0].y == 21.0F);
        assert(geometry.orderedCorners[2].x == 12.0F);
        assert(geometry.orderedCorners[2].y == 19.0F);
    }

    {
        const std::array<Gd22ObbPoint, 4> positive{{
            {2.0F, 3.0F}, {6.0F, 3.0F}, {6.0F, 5.0F}, {2.0F, 5.0F}
        }};
        const auto rect = gd22ObbGetBoundingRect(positive);
        assert(rect.x == 2.0F && rect.y == 3.0F);
        assert(rect.width == 4.0F && rect.height == 2.0F);
    }

    {
        // Original function initializes max extrema to zero; all-negative
        // corners therefore retain zero as the right/top bound.
        const std::array<Gd22ObbPoint, 4> negative{{
            {-6.0F, -5.0F}, {-2.0F, -5.0F}, {-2.0F, -1.0F}, {-6.0F, -1.0F}
        }};
        const auto rect = gd22ObbGetBoundingRect(negative);
        assert(rect.x == -6.0F && rect.y == -5.0F);
        assert(rect.width == 6.0F && rect.height == 5.0F);
    }

    return 0;
}
