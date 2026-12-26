#include "falkana/gameplay/game_object_slope.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>

using namespace falkana::gameplay;

int main() {
    assert(!GameObjectSlopePort::slopeWallLeft(0));
    assert(!GameObjectSlopePort::slopeWallLeft(1));
    assert(GameObjectSlopePort::slopeWallLeft(2));
    assert(GameObjectSlopePort::slopeWallLeft(3));
    assert(GameObjectSlopePort::slopeWallLeft(4));
    assert(!GameObjectSlopePort::slopeWallLeft(5));
    assert(GameObjectSlopePort::slopeWallLeft(6));
    assert(!GameObjectSlopePort::slopeWallLeft(7));

    assert(GameObjectSlopePort::slopeFloorTop(1));
    assert(!GameObjectSlopePort::slopeFloorTop(2));
    assert(GameObjectSlopePort::slopeFloorTop(3));
    assert(!GameObjectSlopePort::slopeFloorTop(4));
    assert(GameObjectSlopePort::slopeFloorTop(5));
    assert(GameObjectSlopePort::slopeFloorTop(6));
    assert(!GameObjectSlopePort::slopeFloorTop(7));

    GameObjectSlopeGeometry slope;
    slope.objectRect = {{0.0f, 2.0f}, {10.0f, 6.0f}};
    slope.boxOffset = {10.0f, 6.0f}; // original float slope = 0.6
    slope.orientationFlag = false;

    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 0.0f) - 8.0) < 1.0e-6);
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 5.0f) - 5.0) < 1.0e-6);
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 10.0f) - 2.0) < 1.0e-6);
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 15.0f) - (-1.0)) < 1.0e-6);

    slope.orientationFlag = true;
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 0.0f) - 2.0) < 1.0e-6);
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 5.0f) - 5.0) < 1.0e-6);
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 10.0f) - 8.0) < 1.0e-6);
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 15.0f) - 11.0) < 1.0e-6);

    slope.applyFloorTopCorrection = true;
    slope.floorTop = true;
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 5.0f) - 1.0) < 1.0e-6);
    slope.floorTop = false;
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 5.0f) - 9.0) < 1.0e-6);

    // The RECT overload chooses the query edge from orientationFlag XOR floorTop.
    slope.applyFloorTopCorrection = false;
    slope.orientationFlag = false;
    slope.floorTop = true;
    const GameObjectRect query{{2.0f, 0.0f}, {6.0f, 6.0f}};
    assert(std::abs(GameObjectSlopePort::slopeYPosForRect(slope, query) - 6.8) < 1.0e-6);
    slope.floorTop = false;
    assert(std::abs(GameObjectSlopePort::slopeYPosForRect(slope, query) - 3.2) < 1.0e-6);

    // Negative CCRect width is not normalized by the original Cocos getters.
    slope.objectRect = {{10.0f, 2.0f}, {-10.0f, 6.0f}};
    slope.orientationFlag = false;
    slope.applyFloorTopCorrection = false;
    assert(std::abs(GameObjectSlopePort::slopeYPos(slope, 5.0f) - 11.0) < 1.0e-6);
}
