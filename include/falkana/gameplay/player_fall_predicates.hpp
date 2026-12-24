#pragma once

namespace falkana::gameplay {

struct PlayerFallState {
    double verticalVelocity{};
    double fallingExtent{}; // original PlayerObject +0x7a8
    bool gravityFlipped{}; // original PlayerObject +0x997
    bool collisionAwareThreshold{}; // OR of original flags +0x99b, +0xb40, +0x99c, +0x549
    bool invertExtent{}; // original PlayerObject +0xa69
};

class PlayerFallPredicates {
public:
    // Exact comparison direction from PlayerObject::playerIsFalling(float).
    static bool isFalling(const PlayerFallState& state, float threshold) noexcept;

    // Reproduces the two branches of PlayerObject::playerIsFallingBugged().
    static bool isFallingBugged(const PlayerFallState& state) noexcept;
};

} // namespace falkana::gameplay
