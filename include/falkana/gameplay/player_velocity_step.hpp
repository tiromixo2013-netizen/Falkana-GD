#pragma once

namespace falkana::gameplay {

struct PlayerVelocityStepInput {
    double currentVelocityAC8{};
    double selectedAcceleration{};
    double directionMultiplier{1.0};
    bool flag988{};
    bool flagB08{};
    int counterB0C{};
    bool flag990{};
};

struct PlayerVelocityStepResult {
    double velocity{};
    bool baseVelocityScaled{};
};

class PlayerVelocityStep {
public:
    // Mirrors updateMove's +0xB6D8 conditional and FMADD at +0xB6FC–+0xB700.
    static PlayerVelocityStepResult apply(
        const PlayerVelocityStepInput&) noexcept;
};

} // namespace falkana::gameplay
