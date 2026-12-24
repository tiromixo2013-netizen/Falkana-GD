#pragma once

#include "falkana/gameplay/gameplay_constants.hpp"

namespace falkana::gameplay {

struct PlayerJumpVelocityStep {
    float scaleRegisterS8{};
    float frameDeltaS11{};
    int flipMod{1};
    float branchScaleS10{1.0F};
};

class PlayerJumpVelocityMath {
public:
    // Preserve the original single-precision FMUL/FNEG sequence before
    // converting the delta to double and passing it to addToYVelocity.
    // The caller supplies the already-selected branch scale and state.
    static double addScaledNegativeDelta(
        double currentVerticalVelocity,
        const PlayerJumpVelocityStep& step,
        double precisionScale = kPlayerVelocityPrecisionScale);
};

} // namespace falkana::gameplay
