#pragma once

#include "falkana/gameplay/gameplay_constants.hpp"

namespace falkana::gameplay {

class PlayerJumpVelocityMath {
public:
    // Exact repeated ARM64 arithmetic slice from updateJump:
    // FMUL s8,s8,s11; SCVTF flipMod; FMUL by flipMod; FMUL by branchScale;
    // FNEG; FCVT to double; addToYVelocity.
    // Branch selection and the source of each scale remain the caller's job.
    static double addScaledNegativeDelta(
        double currentVerticalVelocity,
        float scaleRegisterS8,
        float frameDeltaS11,
        int flipMod,
        float branchScaleS10,
        double precisionScale = kPlayerVelocityPrecisionScale) noexcept;
};

} // namespace falkana::gameplay
