#include "falkana/gameplay/player_modifiers.hpp"

#include <cmath>
#include <stdexcept>

namespace falkana::gameplay {

void snapRotation360(float& rotation, const RotationSnapConstants& constants) {
    if (!std::isfinite(rotation) ||
        !std::isfinite(constants.lowerThreshold) ||
        !std::isfinite(constants.upperThreshold) ||
        !std::isfinite(constants.wrapDelta) ||
        constants.lowerThreshold > constants.upperThreshold ||
        constants.wrapDelta < 0.0F) {
        throw std::invalid_argument("invalid rotation or snap constants");
    }

    if (rotation <= constants.upperThreshold) {
        if (rotation < constants.lowerThreshold) {
            rotation += constants.wrapDelta;
        }
        return;
    }
    rotation -= constants.wrapDelta;
}

} // namespace falkana::gameplay
