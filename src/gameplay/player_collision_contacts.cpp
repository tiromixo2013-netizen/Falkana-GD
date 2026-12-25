#include "falkana/gameplay/player_collision_contacts.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace falkana::gameplay {

void PlayerCollisionContacts::updateTop(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.topCoordinate;
    if (previous == 0.0) {
        state.topCoordinate = contact.coordinate;
    } else if (!state.invertedGravityFlag) {
        state.topCoordinate = std::min(previous, contact.coordinate);
    } else {
        state.topCoordinate = std::max(previous, contact.coordinate);
    }
    if (contact.objectCollisionFlag && callbacks.storeCollision) {
        callbacks.storeCollision(0U, contact.objectId);
    }
}

void PlayerCollisionContacts::updateBottom(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.bottomCoordinate;
    if (previous == 0.0) {
        state.bottomCoordinate = contact.coordinate;
    } else if (!state.invertedGravityFlag) {
        state.bottomCoordinate = std::max(previous, contact.coordinate);
    } else {
        state.bottomCoordinate = std::min(previous, contact.coordinate);
    }
    if (contact.objectCollisionFlag && callbacks.storeCollision) {
        callbacks.storeCollision(1U, contact.objectId);
    }
}

void PlayerCollisionContacts::updateLeft(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.leftCoordinate;
    state.leftCoordinate = previous != 0.0 && contact.coordinate <= previous
        ? previous : contact.coordinate;
    if (contact.objectCollisionFlag) {
        if (callbacks.storeCollision) callbacks.storeCollision(2U, contact.objectId);
        state.leftObjectId = contact.objectId;
        state.rightObjectId = 0U;
        state.leftObjectPointer = contact.objectPointer;
        state.rightObjectPointer = 0U;
    }
}

void PlayerCollisionContacts::updateRight(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.rightCoordinate;
    state.rightCoordinate = previous != 0.0 && previous <= contact.coordinate
        ? previous : contact.coordinate;
    if (contact.objectCollisionFlag) {
        if (callbacks.storeCollision) callbacks.storeCollision(3U, contact.objectId);
        state.rightObjectId = contact.objectId;
        state.leftObjectId = 0U;
        state.rightObjectPointer = contact.objectPointer;
        state.leftObjectPointer = 0U;
    }
}

void PlayerCollisionContacts::update(
    PlayerCollisionContactState& state, PlayerCollisionDirection direction,
    std::uint32_t objectId, const PlayerCollisionContactCallbacks& callbacks) {
    const double halfWidth = static_cast<double>(state.collisionBoxSize.x) * 0.5;
    const double halfHeight = static_cast<double>(state.collisionBoxSize.y) * 0.5;
    switch (direction) {
    case PlayerCollisionDirection::Top:
        updateTop(state, {state.position.y + halfHeight * state.gravitySign, objectId, objectId != 0U}, callbacks);
        break;
    case PlayerCollisionDirection::Bottom:
        updateBottom(state, {state.position.y - halfHeight * state.gravitySign, objectId, objectId != 0U}, callbacks);
        break;
    case PlayerCollisionDirection::Left:
        updateLeft(state, {state.position.x - halfWidth, objectId, objectId != 0U}, callbacks);
        break;
    case PlayerCollisionDirection::Right:
        updateRight(state, {state.position.x + halfWidth, objectId, objectId != 0U}, callbacks);
        break;
    }
}

double PlayerCollisionContacts::setYVelocity(double value, double precisionScale) {
    if (!std::isfinite(value) || !std::isfinite(precisionScale) ||
        precisionScale <= 0.0) {
        throw std::invalid_argument("velocity and precision scale must be finite; scale must be positive");
    }
    // AArch64 FCVTZS wN,dM truncates toward zero and saturates to int32.
    const double truncated = std::trunc(value);
    const double integerPart = std::clamp(
        truncated,
        static_cast<double>(std::numeric_limits<std::int32_t>::min()),
        static_cast<double>(std::numeric_limits<std::int32_t>::max()));
    if (integerPart == value) return value;

    // AArch64 FRINTA rounds to nearest with halfway cases away from zero.
    const double fractionalUnits = std::round((value - integerPart) * precisionScale);
    return integerPart + fractionalUnits / precisionScale;
}

double PlayerCollisionContacts::addToYVelocity(
    double current, double amount, double precisionScale) {
    return setYVelocity(current + amount, precisionScale);
}

} // namespace falkana::gameplay
