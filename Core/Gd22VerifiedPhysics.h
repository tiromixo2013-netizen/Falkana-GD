#pragma once

#include "Gd22DirectPortBatch.h"

namespace falkana::gameplay {

class Gd22VerifiedPhysics final {
public:
    static int flipMod(bool gravityFlipped) noexcept;
    static bool isSafeFlip(const Gd22SafeFlipInput& input) noexcept;
    static bool playerIsFalling(const Gd22FallingInput& input) noexcept;
    static bool playerIsFallingBugged(const Gd22BuggedFallingInput& input) noexcept;
    static bool isFlying(const Gd22FlyingStateInput& input) noexcept;
    static bool playerIsMovingUp(const Gd22MovingUpInput& input) noexcept;
    static GroundJumpRoute evaluateGroundJump(const Gd22GroundJumpInput& input) noexcept;
    static float modifiedSlopeYVelocity(float baseVelocity,
                                        double slopeDifference) noexcept;
    static double setYVelocity(double velocity);
    static double addToYVelocity(double currentVelocity, double delta);
    static core::Gd22StepPlan makeStepPlan(double modifiedFrameDelta,
                                           double timewarp);
};

} // namespace falkana::gameplay
