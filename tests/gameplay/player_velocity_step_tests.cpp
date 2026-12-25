#include "falkana/gameplay/player_velocity_step.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    PlayerVelocityStepInput input{};
    input.currentVelocityAC8 = 10.0;
    input.selectedAcceleration = 0.5;
    input.directionMultiplier = 1.0;
    auto result = PlayerVelocityStep::apply(input);
    assert(!result.baseVelocityScaled);
    assert(result.velocity == 10.5);

    input.directionMultiplier = -1.0;
    result = PlayerVelocityStep::apply(input);
    assert(!result.baseVelocityScaled);
    assert(result.velocity == 9.5);

    input.directionMultiplier = 1.0;
    input.flag988 = true;
    input.counterB0C = 1;
    result = PlayerVelocityStep::apply(input);
    assert(result.baseVelocityScaled);
    assert(result.velocity == 8.5);

    input.flagB08 = true;
    result = PlayerVelocityStep::apply(input);
    assert(!result.baseVelocityScaled);
    assert(result.velocity == 10.5);

    input.flagB08 = false;
    input.flag990 = true;
    result = PlayerVelocityStep::apply(input);
    assert(!result.baseVelocityScaled);
    assert(result.velocity == 10.5);

    input.flag990 = false;
    input.counterB0C = 0;
    result = PlayerVelocityStep::apply(input);
    assert(!result.baseVelocityScaled);
    assert(result.velocity == 10.5);

    input.counterB0C = 1;
    input.flag988 = false;
    result = PlayerVelocityStep::apply(input);
    assert(!result.baseVelocityScaled);
    assert(result.velocity == 10.5);
    return 0;
}
