#pragma once
#include "falkana/gameplay/physics.hpp"
#include <functional>

namespace falkana::gameplay {

// Typed orchestration recovered from PlayerObject::update(float), VA 0x0073F4D8.
// Mode-specific formulas and Cocos virtual calls remain explicit callback seams.
struct PlayerUpdatePortCallbacks {
    float deltaScaleConstant{1.0f};
    bool skipUpdate{};
    bool runMoveUpdate{};
    std::function<void(PlayerState&, float)> updateJump;
    // Encapsulates the recovered mode/flag-dependent vertical acceleration branch.
    std::function<void(PlayerState&, float)> applyVerticalPhysics;
    std::function<void(PlayerState&, float)> updateMove;
    // Must reproduce the original flip/dash/platformer/time-modifier branches.
    std::function<Vec2(const PlayerState&, float)> calculatePositionDelta;
    std::function<void(PlayerState&)> updateJumpVariables;
    std::function<void(PlayerState&)> updateStateVariables;
};

class PlayerUpdatePort {
public:
    // Call once per original PlayerObject::update invocation. Game-layer substeps
    // remain the responsibility of GJBaseGameLayer's recovered update coordinator.
    static void update(PlayerState&, float frameDelta,
                       const PlayerUpdatePortCallbacks&);
};

} // namespace falkana::gameplay
