#include "falkana/gameplay/player_velocity_bounds.hpp"

namespace falkana::gameplay {

namespace {
double clampOriginalUpdateValue(double value) noexcept {
    // Decompiled PlayerObject::update:
    // if (value <= +1000.0) {
    //     if (value < -1000.0) value = -1000.0;
    // } else {
    //     value = +1000.0;
    // }
    if (value <= 1000.0) {
        if (value < -1000.0) {
            value = -1000.0;
        }
    } else {
        value = 1000.0;
    }
    return value;
}
} // namespace

PlayerVelocityBoundsResult PlayerVelocityBounds::apply(
    const PlayerVelocityBoundsInput& input) noexcept {
    PlayerVelocityBoundsResult result{};
    result.verticalVelocity978 = clampOriginalUpdateValue(input.verticalVelocity978);
    result.storedHorizontalVelocityAC8 = input.storedHorizontalVelocityAC8;
    if (input.flagB40) {
        result.storedHorizontalVelocityAC8 =
            clampOriginalUpdateValue(input.storedHorizontalVelocityAC8);
        result.horizontalVelocityClamped = true;
    }
    return result;
}

} // namespace falkana::gameplay
