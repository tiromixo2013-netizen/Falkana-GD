#pragma once

#include <functional>

namespace falkana::gameplay {

struct FlyingGravityFlipState {
    bool flag99C{}; // PlayerObject +0x99C
    bool flag95E{}; // PlayerObject +0x95E
    bool flag95D{}; // PlayerObject +0x95D
    bool gravityFlipped{}; // PlayerObject +0x997
    double verticalVelocity{}; // PlayerObject +0x978
    bool eventManagerPresent{}; // PlayerObject +0xC18
};

struct FlyingGravityFlipCallbacks {
    std::function<void(bool newGravityFlipped, bool updateMode)> flipGravity;
    std::function<void(double velocity, int reason)> setYVelocity;
    std::function<void(int eventId, int value)> gameEventTriggered;
};

struct FlyingGravityFlipResult {
    bool applied{};
    bool eventDispatched{};
};

class FlyingGravityFlipTransition {
public:
    // Reconstructs the +0x99C / +0x95E / +0x95D branch at 0x007354A4–0x00735504.
    static FlyingGravityFlipResult apply(
        FlyingGravityFlipState& state,
        const FlyingGravityFlipCallbacks& callbacks);
};

} // namespace falkana::gameplay
