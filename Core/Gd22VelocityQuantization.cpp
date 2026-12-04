#include "Gd22VelocityQuantization.h"

#include <cmath>

namespace falkana::gameplay {

double Gd22VelocityQuantization::apply(double velocity) {
    const double integerPart = std::trunc(velocity);
    const double fractionalPart = velocity - integerPart;
    if (fractionalPart == 0.0) {
        return velocity;
    }

    // The original routine multiplies the fractional remainder by 1000,
    // applies AArch64 FRINTA (nearest, ties away from zero), then divides
    // by 1000 and adds the truncated integer part.
    return integerPart + (std::round(fractionalPart * 1000.0) / 1000.0);
}

} // namespace falkana::gameplay
