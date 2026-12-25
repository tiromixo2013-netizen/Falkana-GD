#include "falkana/gameplay/player_move_delta.hpp"

#include <cmath>

namespace falkana::gameplay {

PlayerMoveDeltaResult PlayerMoveDeltaMath::calculate(
    const PlayerMoveDeltaInput& input) noexcept {
    // LDR S8,[this+0x9CC]; FCVT D8,S8; LDR D2,[this+0x798]; FMUL D8,D8,D2.
    double scaled = static_cast<double>(input.timeModifier9CC) * input.timeScale798;

    const bool applyCosine =
        input.flag988 && !input.flag67C && !input.flag990;
    if (applyCosine) {
        // Original calls cosf(float(+0x5E0)), then FCVT D0,S0 before FMUL.
        const float cosine = std::cos(input.angle5E0);
        scaled *= static_cast<double>(cosine);
    }

    return {scaled, applyCosine};
}


double PlayerMoveDeltaMath::currentXVelocity(
    bool flagB40, float timeModifier9CC, double timeScale798,
    double storedVelocityAC8) noexcept {
    if (flagB40) {
        return storedVelocityAC8;
    }
    return static_cast<double>(timeModifier9CC) * timeScale798;
}

} // namespace falkana::gameplay
