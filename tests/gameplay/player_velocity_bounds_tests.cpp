#include "falkana/gameplay/player_velocity_bounds.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using namespace falkana::gameplay;

int main() {
    auto result = PlayerVelocityBounds::apply({250.0, 1800.0, false});
    assert(result.verticalVelocity978 == 250.0);
    assert(result.storedHorizontalVelocityAC8 == 1800.0);
    assert(!result.horizontalVelocityClamped);

    result = PlayerVelocityBounds::apply({1500.0, -1800.0, true});
    assert(result.verticalVelocity978 == 1000.0);
    assert(result.storedHorizontalVelocityAC8 == -1000.0);
    assert(result.horizontalVelocityClamped);

    result = PlayerVelocityBounds::apply({-1500.0, 1200.0, true});
    assert(result.verticalVelocity978 == -1000.0);
    assert(result.storedHorizontalVelocityAC8 == 1000.0);

    result = PlayerVelocityBounds::apply({1000.0, -1000.0, true});
    assert(result.verticalVelocity978 == 1000.0);
    assert(result.storedHorizontalVelocityAC8 == -1000.0);

    // The original nested <= / < comparisons route NaN through the +1000
    // assignment branch. std::clamp would not reproduce this behavior.
    const double nan = std::numeric_limits<double>::quiet_NaN();
    result = PlayerVelocityBounds::apply({nan, nan, true});
    assert(result.verticalVelocity978 == 1000.0);
    assert(result.storedHorizontalVelocityAC8 == 1000.0);
    return 0;
}
