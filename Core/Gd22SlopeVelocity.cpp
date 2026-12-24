#include "Gd22SlopeVelocity.h"

namespace falkana::gameplay {

float Gd22SlopeVelocity::apply(float baseVelocity, double slopeDifference) noexcept {
    // The binary stores float-precision literals in double constant-pool slots.
    constexpr double threshold = static_cast<double>(0.1f);
    constexpr double minimumMultiplier = static_cast<double>(0.4f);

    if (!(slopeDifference < threshold))
        return baseVelocity;

    const double scaledDifference = slopeDifference * 10.0;
    const double multiplier = minimumMultiplier < scaledDifference
        ? scaledDifference
        : minimumMultiplier;
    return static_cast<float>(static_cast<double>(baseVelocity) * multiplier);
}

} // namespace falkana::gameplay
