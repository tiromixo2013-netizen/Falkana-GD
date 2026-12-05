#include "Gd22VerifiedPhysics.h"
#include "Gd22ReverseAuditManifest.h"

#include <cassert>
#include <cmath>

int main() {
    using falkana::gameplay::Gd22VerifiedPhysics;
    static_assert(falkana::audit::gd22081Functions.size() == 10);
    static_assert(falkana::audit::isSortedAndNonOverlapping());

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
    assert(Gd22VerifiedPhysics::playerIsMovingUp({1.0, false}));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp({-1.0, false}));
    assert(Gd22VerifiedPhysics::playerIsMovingUp({-1.0, true}));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp({1.0, true}));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp({0.0, false}));
    assert(!Gd22VerifiedPhysics::playerIsMovingUp({-0.0, true}));
    assert(Gd22VerifiedPhysics::evaluateGroundJump(
        {true, true, false, false, false, false, true, false}) ==
        falkana::gameplay::GroundJumpRoute::StandardJump);
    assert(Gd22VerifiedPhysics::evaluateGroundJump(
        {true, true, false, false, false, false, true, true}) ==
        falkana::gameplay::GroundJumpRoute::SpiderJump);
    assert(Gd22VerifiedPhysics::evaluateGroundJump(
        {true, true, false, true, false, false, true, false}) ==
        falkana::gameplay::GroundJumpRoute::None);
    assert(Gd22VerifiedPhysics::evaluateGroundJump(
        {true, true, false, false, true, false, true, false}) ==
        falkana::gameplay::GroundJumpRoute::None);
    assert(Gd22VerifiedPhysics::evaluateGroundJump(
        {true, true, false, false, false, true, false, false}) ==
        falkana::gameplay::GroundJumpRoute::None);
    assert(!Gd22VerifiedPhysics::playerIsMovingUp({NAN, false}));
    assert(std::abs(Gd22VerifiedPhysics::modifiedSlopeYVelocity(10.0f, 0.05) - 5.0f) < 1e-6f);
    assert(std::abs(Gd22VerifiedPhysics::setYVelocity(1.23456) - 1.235) < 1e-12);
    assert(std::abs(Gd22VerifiedPhysics::addToYVelocity(1.0, 0.23456) - 1.235) < 1e-12);
    const auto plan = Gd22VerifiedPhysics::makeStepPlan(1.0 / 60.0, 1.0);
    assert(plan.stepCount >= 1);
    return 0;
}
