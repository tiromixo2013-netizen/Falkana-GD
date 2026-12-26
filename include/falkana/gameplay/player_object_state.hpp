#pragma once

#include "falkana/gameplay/physics.hpp"

#include <cstdint>
#include <map>

namespace falkana::gameplay {

// Narrow, typed state for the verified GD 2.2081 PlayerObject methods.
// These are deliberately separate from PlayerState until Android ARM64 field
// offsets and the full PlayerObject layout are proven.
struct PlayerObjectForceState {
    double yVelocity{};
    double platformerXVelocity{};
    bool isVelocityUncapped{};
    bool isPlatformer{};
    bool affectedByForces{};
    bool isSideways{};
};

// Timers decremented by PlayerObject::updateStateVariables each game update.
// The original transient force vector and jump-pad bookkeeping map are cleared too.
struct PlayerObjectTransientState {
    std::int32_t stateNoAutoJump{};
    std::int32_t stateDartSlide{};
    std::int32_t stateFlipGravity{};
    std::int32_t stateHitHead{};
    std::int32_t stateOnGround{};
    std::int32_t stateBoostX{};
    std::int32_t stateBoostY{};
    std::int32_t maybeStateForce2{};
    std::int32_t stateScale{};
    std::int32_t stateForce{};
    Vec2 stateForceVector{};
    std::map<std::int32_t, bool> jumpPadRelated;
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
