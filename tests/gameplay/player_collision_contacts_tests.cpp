#include "falkana/gameplay/player_collision_contacts.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace falkana::gameplay;

int main() {
    PlayerCollisionContactState state{};
    state.position = {100.0f, 50.0f};
    state.collisionBoxSize = {20.0f, 30.0f};
    state.gravitySign = 1.0;

    std::vector<std::uint8_t> stored;
    std::vector<std::uint32_t> storedIds;
    PlayerCollisionContactCallbacks callbacks;
    callbacks.storeCollision = [&](std::uint8_t direction, std::uint32_t id) {
        stored.push_back(direction);
        storedIds.push_back(id);
    };

    PlayerCollisionContacts::update(state, PlayerCollisionDirection::Top, 41U, callbacks);
    assert(state.topCoordinate == 65.0);
    assert((stored == std::vector<std::uint8_t>{0U}));

    PlayerCollisionContacts::update(state, PlayerCollisionDirection::Bottom, 42U, callbacks);
    assert(state.bottomCoordinate == 35.0);
    assert((stored == std::vector<std::uint8_t>{0U, 1U}));

    PlayerCollisionContacts::updateLeft(state, {90.0, 43U, true, 0x12345000U}, callbacks);
    assert(state.leftCoordinate == 90.0);
    assert(state.leftObjectId == 43U);
    assert(state.rightObjectId == 0U);
    assert(state.leftObjectPointer == 0x12345000U);
    assert(state.rightObjectPointer == 0U);

    PlayerCollisionContacts::updateRight(state, {110.0, 44U, true, 0xABCDEF00U}, callbacks);
    assert(state.rightCoordinate == 110.0);
    assert(state.rightObjectId == 44U);
    assert(state.leftObjectId == 0U);
    assert(state.rightObjectPointer == 0xABCDEF00U);
    assert(state.leftObjectPointer == 0U);
    assert((stored == std::vector<std::uint8_t>{0U, 1U, 2U, 3U}));
    assert((storedIds == std::vector<std::uint32_t>{41U, 42U, 43U, 44U}));

    // Directional extrema follow the original gravity-dependent comparisons.
    PlayerCollisionContacts::updateTop(state, {60.0, 0U});
    assert(state.topCoordinate == 60.0);
    PlayerCollisionContacts::updateTop(state, {62.0, 0U});
    assert(state.topCoordinate == 60.0);
    state.invertedGravityFlag = true;
    PlayerCollisionContacts::updateTop(state, {64.0, 0U});
    assert(state.topCoordinate == 64.0);

    // FCVTZS truncates the integer part; FRINTA rounds fractional thousandths
    // to nearest, with exact half cases away from zero.
    assert(PlayerCollisionContacts::setYVelocity(3.14159, 1000.0) == 3.142);
    assert(PlayerCollisionContacts::setYVelocity(-3.14159, 1000.0) == -3.142);
    assert(PlayerCollisionContacts::setYVelocity(3.0005, 1000.0) == 3.001);
    assert(PlayerCollisionContacts::setYVelocity(-3.0005, 1000.0) == -3.001);
    assert(PlayerCollisionContacts::setYVelocity(3.14159) == 3.142);
    assert(PlayerCollisionContacts::addToYVelocity(1.25, 0.125, 1000.0) == 1.375);
    return 0;
}
