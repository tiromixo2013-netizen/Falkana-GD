#include "falkana/gameplay/player_movement_damping.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    PlayerMovementDampingInput velocity{};
    velocity.value = 10.0;
    velocity.frameDelta = 0.5;
    auto result = PlayerMovementDamping::applyVelocity(velocity);
    assert(result.dampingMultiplier == 1.0);
    assert(std::fabs(result.value - 9.0) < 1.0e-12);

    velocity.flagAF8 = true;
    result = PlayerMovementDamping::applyVelocity(velocity);
    assert(result.dampingMultiplier == 0.15);
    assert(std::fabs(result.value - 9.85) < 1.0e-12);

    velocity.flagAF8 = false;
    velocity.flagB28 = true;
    result = PlayerMovementDamping::applyVelocity(velocity);
    assert(result.dampingMultiplier == 0.15);
    assert(std::fabs(result.value - 9.85) < 1.0e-12);

    PlayerAccelerationDampingInput acceleration{};
    acceleration.value = 0.5F;
    acceleration.frameDelta = 1.0;
    result = {};
    const auto accelerationResult =
        PlayerMovementDamping::applyAcceleration(acceleration);
    assert(accelerationResult.dampingMultiplier == 1.0);
    assert(std::fabs(accelerationResult.value - 0.4F) < 1.0e-7F);
    assert(accelerationResult.clearAccelerationFlag);

    acceleration.value = 5.0F;
    acceleration.flagB28 = true;
    const auto retained =
        PlayerMovementDamping::applyAcceleration(acceleration);
    assert(retained.dampingMultiplier == 0.15);
    assert(std::fabs(retained.value - 4.85F) < 1.0e-6F);
    assert(!retained.clearAccelerationFlag);

    acceleration.value = 0.0F;
    const auto zero = PlayerMovementDamping::applyAcceleration(acceleration);
    assert(zero.value == 0.0F);
    assert(zero.clearAccelerationFlag);
    return 0;
}
