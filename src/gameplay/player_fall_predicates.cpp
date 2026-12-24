#include "falkana/gameplay/player_fall_predicates.hpp"

namespace falkana::gameplay {

bool PlayerFallPredicates::isFalling(
    const PlayerFallState& state, float threshold) noexcept {
    const double value = static_cast<double>(threshold);
    if (!state.gravityFlipped) {
        return state.verticalVelocity < value;
    }
    return -value < state.verticalVelocity;
}

bool PlayerFallPredicates::isFallingBugged(
    const PlayerFallState& state) noexcept {
    const double extent = state.fallingExtent;
    if (state.collisionAwareThreshold) {
        const float threshold = static_cast<float>(extent + extent);
        return isFalling(state, threshold);
    }

    float ordinaryThreshold = static_cast<float>(extent);
    if (state.invertExtent) ordinaryThreshold = -ordinaryThreshold;

    if (!state.gravityFlipped) {
        // The original adds these as float values before promoting for comparison.
        return state.verticalVelocity <
            static_cast<double>(ordinaryThreshold + ordinaryThreshold);
    }

    // The flipped branch keeps the original extent as double.
    return extent + extent < state.verticalVelocity;
}

} // namespace falkana::gameplay
