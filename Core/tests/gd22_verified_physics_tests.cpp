#include "Gd22VerifiedPhysics.h"

#include <cassert>
#include <cmath>

int main() {
    using falkana::gameplay::Gd22VerifiedPhysics;

    assert(Gd22VerifiedPhysics::flipMod(false) == 1);
    assert(Gd22VerifiedPhysics::flipMod(true) == -1);
    assert(!Gd22VerifiedPhysics::isSafeFlip({0.0, 100.0, 1.0f}));
    assert(Gd22VerifiedPhysics::isSafeFlip({10.0, 10.5, 1.0f}));
    assert(!Gd22VerifiedPhysics::isSafeFlip({10.0, 11.0, 1.0f}));
    assert(Gd22VerifiedPhysics::playerIsFalling({0.5, false, 1.0f}));
    assert(!Gd22VerifiedPhysics::playerIsFalling({2.0, false, 1.0f}));
    assert(Gd22VerifiedPhysics::playerIsFalling({-0.5, true, 1.0f}));
    assert(!Gd22VerifiedPhysics::playerIsFalling({-2.0, true, 1.0f}));
    assert(Gd22VerifiedPhysics::playerIsFallingBugged(
        {0.4, 0.5, false, false, false, false, false, false}));
    assert(Gd22VerifiedPhysics::playerIsFallingBugged(
        {0.4, 1.0, false, true, false, false, false, false}));
    assert(Gd22VerifiedPhysics::isFlying({true, false, false, false}));
    assert(Gd22VerifiedPhysics::isFlying({false, false, true, false}));
    assert(!Gd22VerifiedPhysics::isFlying({false, false, false, false}));
    assert(Gd22VerifiedPhysics::playerIsMovingUp(1.0, false));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp(-1.0, false));
    assert(Gd22VerifiedPhysics::playerIsMovingUp(-1.0, true));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp(1.0, true));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp(0.0, false));
    assert(Gd22VerifiedPhysics::activeMode({true, false, false, false, false, false}) == 5);
    assert(Gd22VerifiedPhysics::activeMode({false, false, false, false, true, false}) == 16);
    assert(Gd22VerifiedPhysics::activeMode({false, false, false, false, false, false}) == 6);
    assert(Gd22VerifiedPhysics::activeMode({false, false, false, false, false, true}) == 33);
    assert(!Gd22VerifiedPhysics::isInBasicMode({true, false, false, false, true, false}));
    assert(Gd22VerifiedPhysics::isInBasicMode({false, false, false, false, true, true}));
    assert(!Gd22VerifiedPhysics::isInBasicMode({false, false, false, false, false, true}));
    assert(std::abs(Gd22VerifiedPhysics::modifiedSlopeYVelocity(10.0f, 0.05) - 5.0f) < 1e-6f);
    assert(std::abs(Gd22VerifiedPhysics::setYVelocity(1.23456) - 1.235) < 1e-12);
    assert(std::abs(Gd22VerifiedPhysics::addToYVelocity(1.0, 0.23456) - 1.235) < 1e-12);
    const auto plan = Gd22VerifiedPhysics::makeStepPlan(1.0 / 60.0, 1.0);
    assert(plan.stepCount >= 1);
    return 0;
}
