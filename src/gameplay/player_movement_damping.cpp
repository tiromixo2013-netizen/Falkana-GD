#include "falkana/gameplay/player_movement_damping.hpp"

#include <cmath>

namespace falkana::gameplay {
namespace {

double multiplierFor(bool flagAF8, bool flagB28) noexcept {
    return (flagAF8 || flagB28) ? 0.15 : 1.0;
}

double damp(double value, double frameDelta, double multiplier) noexcept {
    // Preserve the ARM64 FP operation order:
    // FNEG 0.2; FMUL by value; FMUL by frame delta; FMADD into value.
    const double negativeRate = -0.2;
    const double scaledValue = value * negativeRate;
    const double scaledDelta = frameDelta * scaledValue;
    return std::fma(scaledDelta, multiplier, value);
}

} // namespace

PlayerMovementDampingResult PlayerMovementDamping::applyVelocity(
    const PlayerMovementDampingInput& input) noexcept {
    const double multiplier = multiplierFor(input.flagAF8, input.flagB28);
    return {damp(input.value, input.frameDelta, multiplier), multiplier};
}

PlayerAccelerationDampingResult PlayerMovementDamping::applyAcceleration(
    const PlayerAccelerationDampingInput& input) noexcept {
    const double multiplier = multiplierFor(input.flagAF8, input.flagB28);
    const double source = static_cast<double>(input.value);
    const float updated = static_cast<float>(
        damp(source, input.frameDelta, multiplier));
    return {updated, std::fabs(updated) < 1.0F, multiplier};
}

} // namespace falkana::gameplay
