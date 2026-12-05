#pragma once

#include "Gd22DirectPortBatch.h"

namespace falkana::gameplay {

// Compiled entry points for the isolated Geometry Dash 2.2081 routines that
// have been reverse-engineered and ported independently of Cocos/Axmol.
class Gd22VerifiedPhysics final {
public:
    static int flipMod(bool gravityFlipped) noexcept;
    static bool isSafeFlip(const Gd22SafeFlipInput& input) noexcept;
    static bool playerIsFalling(const Gd22FallingInput& input) noexcept;
    static float modifiedSlopeYVelocity(float baseVelocity,
                                        double slopeDifference) noexcept;
    static double setYVelocity(double velocity);
    static core::Gd22StepPlan makeStepPlan(double modifiedFrameDelta,
                                           double timewarp);
};

} // namespace falkana::gameplay
