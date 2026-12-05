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
    return 0;
}
