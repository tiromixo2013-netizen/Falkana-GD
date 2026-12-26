#include "falkana/gameplay/player_object_state.hpp"

#include <cmath>

namespace falkana::gameplay {
namespace {
constexpr float kDegreesToRadians = 0.01745329251994329576923690768489f;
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
        const float radians = rotationDegrees * kDegreesToRadians;
        float x = std::cos(radians);
        float y = std::sin(radians);
        const float length = std::sqrt(x * x + y * y);

        if (length > 0.0f) {
            x *= staticForce / length;
            y *= staticForce / length;

            if (state.isSideways) {
                const double oldY = y;
                y = x;
                x = oldY;
            }

            updatePlayerForce(state,
                Vec2{x, y}, additive);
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
    --state.stateNoAutoJump;
    --state.stateDartSlide;
    --state.stateFlipGravity;
    --state.stateHitHead;
    --state.stateOnGround;
    --state.stateBoostX;
    --state.stateBoostY;
    --state.maybeStateForce2;
    --state.stateScale;
    --state.stateForce;
    state.stateForceVector = {};
    state.jumpPadRelated.clear();
}

void PlayerObjectStatePort::resetStateVariables(
    PlayerObjectTransientState& state) noexcept {
    state.stateNoAutoJump = 0;
    state.stateDartSlide = 0;
    state.stateFlipGravity = 0;
    state.stateHitHead = 0;
    state.stateOnGround = 0;
    state.stateBoostX = 0;
    state.stateBoostY = 0;
    state.maybeStateForce2 = 0;
    state.stateScale = 0;
    state.stateForce = 0;
    state.stateForceVector = {};
    state.jumpPadRelated.clear();
}

} // namespace falkana::gameplay
