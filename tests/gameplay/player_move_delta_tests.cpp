#include "falkana/gameplay/player_move_delta.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    PlayerMoveDeltaInput input{};
    input.timeModifier9CC = 0.75F;
    input.timeScale798 = 0.5;
    input.angle5E0 = 0.0F;

    auto result = PlayerMoveDeltaMath::calculate(input);
    assert(result.scaledDelta == 0.375);
    assert(!result.cosineModifierApplied);

    input.flag988 = true;
    input.flag67C = false;
    input.flag990 = false;
    result = PlayerMoveDeltaMath::calculate(input);
    assert(result.cosineModifierApplied);
    assert(result.scaledDelta == 0.375);

    input.angle5E0 = 1.0F;
    result = PlayerMoveDeltaMath::calculate(input);
    const float expectedCosine = std::cos(1.0F);
    const double expected = static_cast<double>(0.75F) * 0.5 *
                            static_cast<double>(expectedCosine);
    assert(result.cosineModifierApplied);
    assert(result.scaledDelta == expected);

    input.flag67C = true;
    result = PlayerMoveDeltaMath::calculate(input);
    assert(!result.cosineModifierApplied);
    assert(result.scaledDelta == 0.375);

    input.flag67C = false;
    input.flag990 = true;
    result = PlayerMoveDeltaMath::calculate(input);
    assert(!result.cosineModifierApplied);
    assert(result.scaledDelta == 0.375);

    input.flag988 = false;
    input.flag990 = false;
    result = PlayerMoveDeltaMath::calculate(input);
    assert(!result.cosineModifierApplied);
    assert(result.scaledDelta == 0.375);
    PlayerCurrentXVelocityInput normalVelocity{};
    normalVelocity.timeModifier9CC = 0.75F;
    normalVelocity.timeScale798 = 0.5;
    normalVelocity.storedVelocityAC8 = 99.0;
    assert(PlayerMoveDeltaMath::currentXVelocity(normalVelocity) == 0.375);

    PlayerCurrentXVelocityInput storedVelocity{};
    storedVelocity.flagB40 = true;
    storedVelocity.timeModifier9CC = 0.75F;
    storedVelocity.timeScale798 = 0.5;
    storedVelocity.storedVelocityAC8 = -3.25;
    assert(PlayerMoveDeltaMath::currentXVelocity(storedVelocity) == -3.25);
    return 0;
}
