#include "falkana/gameplay/player_collision_contacts.hpp"

#include <cmath>
#include <stdexcept>

namespace falkana::gameplay {

void PlayerCollisionContacts::updateTop(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.topCoordinate;
    if (previous == 0.0) {
        state.topCoordinate = contact.coordinate;
    } else if (state.gravitySign >= 0.0) {
        state.topCoordinate = std::min(previous, contact.coordinate);
    } else {
        state.topCoordinate = std::max(previous, contact.coordinate);
    }
    if (contact.objectId != 0U && callbacks.storeCollision) {
        callbacks.storeCollision(0U);
    }
}

void PlayerCollisionContacts::updateBottom(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.bottomCoordinate;
    if (previous == 0.0) {
        state.bottomCoordinate = contact.coordinate;
    } else if (state.gravitySign >= 0.0) {
        state.bottomCoordinate = std::max(previous, contact.coordinate);
    } else {
        state.bottomCoordinate = std::min(previous, contact.coordinate);
    }
    if (contact.objectId != 0U && callbacks.storeCollision) {
        callbacks.storeCollision(1U);
    }
}

void PlayerCollisionContacts::updateLeft(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.leftCoordinate;
    state.leftCoordinate = previous != 0.0 && contact.coordinate <= previous
        ? previous : contact.coordinate;
    if (contact.objectId != 0U) {
        if (callbacks.storeCollision) callbacks.storeCollision(2U);
        state.leftObjectId = contact.objectId;
        state.rightObjectId = 0U;
    }
}

void PlayerCollisionContacts::updateRight(
    PlayerCollisionContactState& state, const PlayerCollisionContact& contact,
    const PlayerCollisionContactCallbacks& callbacks) {
    const double previous = state.rightCoordinate;
    state.rightCoordinate = previous != 0.0 && previous <= contact.coordinate
        ? previous : contact.coordinate;
    if (contact.objectId != 0U) {
        if (callbacks.storeCollision) callbacks.storeCollision(3U);
        state.rightObjectId = contact.objectId;
        state.leftObjectId = 0U;
    }
}

void PlayerCollisionContacts::update(
    PlayerCollisionContactState& state, PlayerCollisionDirection direction,
    std::uint32_t objectId, const PlayerCollisionContactCallbacks& callbacks) {
    const double halfWidth = static_cast<double>(state.collisionBoxSize.x) * 0.5;
    const double halfHeight = static_cast<double>(state.collisionBoxSize.y) * 0.5;
    switch (direction) {
    case PlayerCollisionDirection::Top:
        updateTop(state, {state.position.y + halfHeight * state.gravitySign, objectId}, callbacks);
        break;
    case PlayerCollisionDirection::Bottom:
        updateBottom(state, {state.position.y - halfHeight * state.gravitySign, objectId}, callbacks);
        break;
    case PlayerCollisionDirection::Left:
        updateLeft(state, {state.position.x - halfWidth, objectId}, callbacks);
        break;
    case PlayerCollisionDirection::Right:
        updateRight(state, {state.position.x + halfWidth, objectId}, callbacks);
        break;
    }
}

double PlayerCollisionContacts::setYVelocity(double value, double precisionScale) {
    if (!std::isfinite(value) || !std::isfinite(precisionScale) ||
        precisionScale <= 0.0) {
        throw std::invalid_argument("velocity and precision scale must be finite; scale must be positive");
    }
    const double integerPart = std::trunc(value);
    if (integerPart == value) return value;
    return integerPart +
        std::trunc((value - integerPart) * precisionScale) / precisionScale;
}

double PlayerCollisionContacts::addToYVelocity(
    double current, double amount, double precisionScale) {
    return setYVelocity(current + amount, precisionScale);
}

} // namespace falkana::gameplay
