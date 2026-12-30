#pragma once

namespace falkana::gameplay {

// Exact mode/scale coefficient selection in PlayerObject::update(float).
// Raw byte offsets are preserved until the entire PlayerObject mode map is proven.
struct PlayerVerticalAccelerationInput {
    float jumpDelta{};             // incoming frame delta * 0.9f
    float fieldB60{};               // PlayerObject +0xB60 (float)
    float vehicleScale9C8{1.0F};    // PlayerObject +0x9C8 (float)
    int forceStateB58{};            // PlayerObject +0xB58 (signed int)
    bool flag991{};
    bool flag992{};
    bool flag99C{};
    bool flag993{};
    bool flag996{};
    bool flag995{};
    bool gravityFlipped997{};
    double jumpTimer810{};
};

struct PlayerVerticalAccelerationResult {
    float selectedCoefficient{};
    double accelerationDelta{};
    double jumpTimer810{};
    bool setFlag92A{};
    bool accelerationApplied{};
    bool jumpTimerChanged{};
};

class PlayerVerticalAcceleration {
public:
    // Mirrors the coefficient branch and side effects immediately following
    // PlayerObject::updateJump in Android 2.2081 PlayerObject::update.
    static PlayerVerticalAccelerationResult calculate(
        const PlayerVerticalAccelerationInput&) noexcept;
};

} // namespace falkana::gameplay
