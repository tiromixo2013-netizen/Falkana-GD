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

float Gd22VerifiedPhysics::modifiedSlopeYVelocity(
    float baseVelocity, double slopeDifference) noexcept {
    return Gd22SlopeVelocity::apply(baseVelocity, slopeDifference);
}

double Gd22VerifiedPhysics::setYVelocity(double velocity) {
    return Gd22VelocityQuantization::apply(velocity);
}

core::Gd22StepPlan Gd22VerifiedPhysics::makeStepPlan(
    double modifiedFrameDelta, double timewarp) {
    return core::Gd22StepPlan::make(modifiedFrameDelta, timewarp);
}

} // namespace falkana::gameplay
