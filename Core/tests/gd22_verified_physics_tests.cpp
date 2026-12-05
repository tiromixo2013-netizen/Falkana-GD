#include "Gd22VerifiedPhysics.h"

#include <cassert>
#include <cmath>

int main() {
    using falkana::gameplay::Gd22FallingInput;
    using falkana::gameplay::Gd22SafeFlipInput;
    using falkana::gameplay::Gd22VerifiedPhysics;

    assert(Gd22VerifiedPhysics::flipMod(false) == 1);
    assert(Gd22VerifiedPhysics::flipMod(true) == -1);
    assert(!Gd22VerifiedPhysics::isSafeFlip({0.0, 100.0, 1.0f}));
    assert(Gd22VerifiedPhysics::isSafeFlip({10.0, 10.5, 1.0f}));
    assert(!Gd22VerifiedPhysics::isSafeFlip({10.0, 11.0, 1.0f}));
    assert(Gd22VerifiedPhysics::playerIsFalling({2.0, false, 1.0f}));
    assert(!Gd22VerifiedPhysics::playerIsFalling({-2.0, true, 1.0f}));
    assert(std::abs(Gd22VerifiedPhysics::modifiedSlopeYVelocity(10.0f, 0.05) - 5.0f) < 1e-6f);
    assert(std::abs(Gd22VerifiedPhysics::setYVelocity(1.23456) - 1.235) < 1e-12);
    const auto plan = Gd22VerifiedPhysics::makeStepPlan(1.0 / 60.0, 1.0);
    assert(plan.stepCount >= 1);
    return 0;
}
