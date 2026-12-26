#include "falkana/gameplay/player_object_state.hpp"

#include <cmath>

namespace falkana::gameplay {
namespace {
constexpr double kDegreesToRadians = 0.01745329251994329576923690768489;
}

void PlayerObjectStatePort::updatePlayerForce(
    PlayerObjectForceState& state, Vec2 velocity, bool additive) noexcept {
    state.isVelocityUncapped = true;

    double yVelocity = static_cast<double>(velocity.y);
    if (additive)
        yVelocity += state.yVelocity;
    state.yVelocity = yVelocity;

    if (state.isPlatformer) {
        double xVelocity = static_cast<double>(velocity.x);
        if (additive)
            xVelocity += state.platformerXVelocity;
        state.platformerXVelocity = xVelocity;
        state.affectedByForces = true;
    }
}

void PlayerObjectStatePort::updateStaticForce(
    PlayerObjectForceState& state, float rotationDegrees,
    float staticForce, bool additive) noexcept {
    if (staticForce != 0.0f || additive) {
        const double radians = static_cast<double>(rotationDegrees) * kDegreesToRadians;
        double x = std::cos(radians);
        double y = std::sin(radians);
        const double length = std::hypot(x, y);

        if (length > 0.0) {
            x *= static_cast<double>(staticForce) / length;
            y *= static_cast<double>(staticForce) / length;

            if (state.isSideways) {
                const double oldY = y;
                y = x;
                x = oldY;
            }

            updatePlayerForce(state,
                Vec2{static_cast<float>(x), static_cast<float>(y)}, additive);
        }
    } else {
        state.isVelocityUncapped = false;
        state.yVelocity = 0.0;

        if (state.isPlatformer) {
            state.platformerXVelocity = 0.0;
            state.affectedByForces = false;
        }
    }
}

void PlayerObjectStatePort::updateStateVariables(
    PlayerObjectTransientState& state) noexcept {
    --state.noAutoJumpTimer;
    --state.allowDartSlideTimer;
    --state.flipBlockTimer;
    --state.allowHeadHitTimer;
    --state.groundHitTimer;
    --state.boostXTimer;
    --state.boostYTimer;
    --state.maybeStateForce2;
    --state.scaleChangeTimer;
    --state.forceTimer;
    state.forceVector = {};
    state.activeForceIDs.clear();
}

void PlayerObjectStatePort::resetStateVariables(
    PlayerObjectTransientState& state) noexcept {
    state.noAutoJumpTimer = 0;
    state.allowDartSlideTimer = 0;
    state.flipBlockTimer = 0;
    state.allowHeadHitTimer = 0;
    state.groundHitTimer = 0;
    state.boostXTimer = 0;
    state.boostYTimer = 0;
    state.maybeStateForce2 = 0;
    state.scaleChangeTimer = 0;
    state.forceTimer = 0;
    state.forceVector = {};
    state.activeForceIDs.clear();
}

} // namespace falkana::gameplay
