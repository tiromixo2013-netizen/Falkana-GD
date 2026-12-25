#pragma once

namespace falkana::gameplay {

struct PlayerMovementDampingInput {
    double value{};
    double frameDelta{};
    bool flagAF8{};
    bool flagB28{};
};

struct PlayerMovementDampingResult {
    double value{};
    double dampingMultiplier{1.0};
};

struct PlayerAccelerationDampingInput {
    float value{};
    double frameDelta{};
    bool flagAF8{};
    bool flagB28{};
};

struct PlayerAccelerationDampingResult {
    float value{};
    bool clearAccelerationFlag{};
    double dampingMultiplier{1.0};
};

class PlayerMovementDamping {
public:
    // Mirrors the updateMove damping arithmetic at Ghidra 0x0072BA74–0x0072BA9C.
    static PlayerMovementDampingResult applyVelocity(
        const PlayerMovementDampingInput&) noexcept;

    // Mirrors the +0xAE4 accumulator decay at Ghidra 0x0072B754–0x0072B798.
    // The original performs the arithmetic in double, converts to float, stores,
    // then clears +0xAE0 when abs(new value) is below 1.0f.
    static PlayerAccelerationDampingResult applyAcceleration(
        const PlayerAccelerationDampingInput&) noexcept;
};

} // namespace falkana::gameplay
