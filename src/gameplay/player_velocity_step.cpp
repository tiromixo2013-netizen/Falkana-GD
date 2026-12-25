#include "falkana/gameplay/player_velocity_step.hpp"

#include <cmath>

namespace falkana::gameplay {

PlayerVelocityStepResult PlayerVelocityStep::apply(
    const PlayerVelocityStepInput& input) noexcept {
    const bool scaleBase =
        input.flag988 && !input.flagB08 && input.counterB0C > 0 &&
        !input.flag990;

    const double base = scaleBase
        ? input.currentVelocityAC8 * 0.8
        : input.currentVelocityAC8;

    // The original instruction is FMADD D0,D13,D4,D0.
    return {std::fma(input.selectedAcceleration,
                     input.directionMultiplier, base),
            scaleBase};
}

} // namespace falkana::gameplay
