#pragma once

#include "falkana/gameplay/physics.hpp"

#include <cstdint>
#include <map>

namespace falkana::gameplay {

// Narrow, typed state for the verified GD 2.2081 PlayerObject methods.
// These are deliberately separate from PlayerState until Android ARM64 field
// offsets and the full PlayerObject layout are proven.
struct PlayerObjectForceState {
    double yVelocity{}; // PlayerObject +0x978
    double platformerXVelocity{}; // PlayerObject +0xAC8
    bool isVelocityUncapped{}; // PlayerObject +0x92A
    bool isPlatformer{}; // PlayerObject +0xB40
    bool affectedByForces{}; // PlayerObject +0xB64
    bool isSideways{}; // PlayerObject +0x99B
};

// Timers decremented by PlayerObject::updateStateVariables each game update.
// The original transient force vector and jump-pad bookkeeping map are cleared too.
struct PlayerObjectTransientState {
    std::int32_t stateNoAutoJump{}; // +0xB44
    std::int32_t stateDartSlide{}; // +0xB48
    std::int32_t stateFlipGravity{}; // +0xB50
    std::int32_t stateHitHead{}; // +0xB4C
    std::int32_t stateOnGround{}; // +0xAAC
    std::int32_t stateBoostX{}; // +0xAB4
    std::int32_t stateBoostY{}; // +0xAB8
    std::int32_t maybeStateForce2{}; // +0xABC
    std::int32_t stateScale{}; // +0xAC0
    std::int32_t stateForce{}; // +0xB58
    Vec2 stateForceVector{}; // +0xB5C
    std::map<std::int32_t, bool> jumpPadRelated; // tree root/header at +0xB68
};

class PlayerObjectStatePort {
public:
    // Port of verified 2.2081 PlayerObject::updatePlayerForce.
    static void updatePlayerForce(PlayerObjectForceState&, Vec2 velocity, bool additive) noexcept;

    // Port of verified 2.2081 PlayerObject::updateStaticForce.
    static void updateStaticForce(PlayerObjectForceState&, float rotationDegrees,
                                  float staticForce, bool additive) noexcept;

    // Port of verified 2.2081 PlayerObject::updateStateVariables.
    static void updateStateVariables(PlayerObjectTransientState&) noexcept;

    // Port of verified 2.2081 PlayerObject::resetStateVariables.
    static void resetStateVariables(PlayerObjectTransientState&) noexcept;
};

} // namespace falkana::gameplay
