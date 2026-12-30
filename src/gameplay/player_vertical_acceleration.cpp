#include "falkana/gameplay/player_vertical_acceleration.hpp"

namespace falkana::gameplay {

PlayerVerticalAccelerationResult PlayerVerticalAcceleration::calculate(
    const PlayerVerticalAccelerationInput& input) noexcept {
    // Initial S-register value is 0.9f. The force-state fast path overrides it
    // with 0.1f and skips all vehicle/mode coefficient selection.
    float coefficient = 0.9F;
    const bool accelerationApplied = input.forceStateB58 >= 1;
    if (!accelerationApplied) {
        // update() jumps directly to its movement label when +0xB58 < 1;
        // 0.1f is retained for later branches, not applied as gravity here.
        coefficient = 0.1F;
    } else if (input.flag991) {
        coefficient = input.vehicleScale9C8 == 1.0F ? 0.47F : 0.5875F;
    } else if (input.flag992) {
        coefficient = input.vehicleScale9C8 == 1.0F ? 0.58F : 0.725F;
    } else if (input.flag99C) {
        coefficient = input.vehicleScale9C8 == 1.0F
            ? 0.4F : 0.6153846383094788F;
    } else if (input.flag993 || input.flag996) {
        coefficient = 0.6F;
    } else if (!input.flag995) {
        coefficient = 1.0F;
    }

    // Original evaluates both products in float, then widens the result to double.
    float deltaFloat = 0.0F;
    if (accelerationApplied) {
        deltaFloat = input.jumpDelta * input.fieldB60;
        deltaFloat = deltaFloat * coefficient;
    }
    const double delta = static_cast<double>(deltaFloat);

    double timer = input.jumpTimer810;
    bool timerChanged = false;
    if ((!input.gravityFlipped997 && delta > 0.0) ||
        (input.gravityFlipped997 && delta < 0.0)) {
        // Binary double literal 12.94, then divide, then multiply by 1.5.
        timer += (delta / 12.9399995803833) * 1.5;
        timerChanged = true;
    }

    return {coefficient, delta, timer, delta != 0.0, accelerationApplied, timerChanged};
}

} // namespace falkana::gameplay
