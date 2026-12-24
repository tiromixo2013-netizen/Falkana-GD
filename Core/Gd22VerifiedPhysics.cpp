#include "Gd22VerifiedPhysics.h"

namespace falkana::gameplay {

int Gd22VerifiedPhysics::flipMod(bool gravityFlipped) noexcept {
    return Gd22OriginalPredicates::flipMod(gravityFlipped);
}

bool Gd22VerifiedPhysics::isSafeFlip(const Gd22SafeFlipInput& input) noexcept {
    return Gd22OriginalPredicates::isSafeFlip(input);
}

bool Gd22VerifiedPhysics::playerIsFalling(const Gd22FallingInput& input) noexcept {
    return Gd22OriginalPredicates::playerIsFalling(input);
}

bool Gd22VerifiedPhysics::playerIsFallingBugged(
    const Gd22BuggedFallingInput& input) noexcept {
    return Gd22OriginalPredicates::playerIsFallingBugged(input);
}

bool Gd22VerifiedPhysics::isFlying(const Gd22FlyingStateInput& input) noexcept {
    return Gd22OriginalPredicates::isFlying(input);
}

int Gd22VerifiedPhysics::activeMode(const Gd22FlyingStateInput& input) noexcept {
    return Gd22OriginalPredicates::activeMode(input);
}

bool Gd22VerifiedPhysics::isInBasicMode(const Gd22FlyingStateInput& input) noexcept {
    return Gd22OriginalPredicates::isInBasicMode(input);
}

bool Gd22VerifiedPhysics::playerIsMovingUp(
    double yVelocity, bool gravityFlipped) noexcept {
    return Gd22OriginalPredicates::playerIsMovingUp(yVelocity, gravityFlipped);
}

float Gd22VerifiedPhysics::modifiedSlopeYVelocity(
    float baseVelocity, double slopeDifference) noexcept {
    return Gd22SlopeVelocity::apply(baseVelocity, slopeDifference);
}

double Gd22VerifiedPhysics::setYVelocity(double velocity) {
    return Gd22VelocityQuantization::apply(velocity);
}

double Gd22VerifiedPhysics::addToYVelocity(double currentVelocity, double delta) {
    return Gd22VelocityQuantization::apply(currentVelocity + delta);
}

core::Gd22StepPlan Gd22VerifiedPhysics::makeStepPlan(
    double modifiedFrameDelta, double timewarp) {
    return core::Gd22StepPlan::make(modifiedFrameDelta, timewarp);
}

} // namespace falkana::gameplay
