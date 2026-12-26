#pragma once

#include "falkana/gameplay/physics.hpp"

#include <cstdint>
#include <vector>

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
// forceVector and activeForceIDs are cleared in the same call.
struct PlayerObjectTransientState {
    std::int32_t noAutoJumpTimer{};
    std::int32_t allowDartSlideTimer{};
    std::int32_t flipBlockTimer{};
    std::int32_t allowHeadHitTimer{};
    std::int32_t groundHitTimer{};
    std::int32_t boostXTimer{};
    std::int32_t boostYTimer{};
    std::int32_t maybeStateForce2{};
    std::int32_t scaleChangeTimer{};
    std::int32_t forceTimer{};
    Vec2 forceVector{};
    std::vector<std::int32_t> activeForceIDs;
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
