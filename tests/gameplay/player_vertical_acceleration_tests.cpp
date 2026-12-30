#include "falkana/gameplay/player_vertical_acceleration.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    PlayerVerticalAccelerationInput input{};
    input.jumpDelta = 0.9F;
    input.fieldB60 = 10.0F;
    input.forceStateB58 = 1;
    auto result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 1.0F);
    assert(result.accelerationApplied);
    assert(result.accelerationDelta == static_cast<double>(0.9F * 10.0F * 1.0F));
    assert(result.setFlag92A);
    assert(result.jumpTimerChanged);
    assert(result.jumpTimer810 > 0.0);

    input.flag995 = true;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.9F);

    input.flag993 = true;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.6F);

    input.flag993 = false;
    input.flag996 = true;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.6F);

    input.flag996 = false;
    input.flag99C = true;
    input.vehicleScale9C8 = 1.0F;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.4F);

    input.vehicleScale9C8 = 0.8F;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.6153846383094788F);

    input.flag99C = false;
    input.flag992 = true;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.725F);
    input.vehicleScale9C8 = 1.0F;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.58F);

    input.flag992 = false;
    input.flag991 = true;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.47F);
    input.vehicleScale9C8 = 0.8F;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.5875F);

    input.forceStateB58 = 0;
    input.jumpTimer810 = 7.0;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.selectedCoefficient == 0.1F);
    assert(!result.accelerationApplied);
    assert(result.accelerationDelta == 0.0);
    assert(!result.setFlag92A);
    assert(!result.jumpTimerChanged);
    assert(result.jumpTimer810 == 7.0);

    // Gravity inversion reverses the timer-accumulation sign gate.
    input.forceStateB58 = 1;
    input.flag991 = false;
    input.flag992 = false;
    input.flag995 = false;
    input.gravityFlipped997 = true;
    input.jumpTimer810 = 5.0;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.accelerationDelta > 0.0);
    assert(!result.jumpTimerChanged);
    input.fieldB60 = -10.0F;
    result = PlayerVerticalAcceleration::calculate(input);
    assert(result.accelerationDelta < 0.0);
    assert(result.jumpTimerChanged);
    assert(result.jumpTimer810 < 5.0);
    return 0;
}
