#pragma once

#include "falkana/gameplay/physics.hpp"
#include "falkana/gameplay/gameplay_constants.hpp"

#include <cstdint>
#include <functional>

namespace falkana::gameplay {

// Recovered from PlayerObject::updateCollide{Top,Bottom,Left,Right} and
// PlayerObject::updateCollide at 0x0072332c..0x00724310.
enum class PlayerCollisionDirection : std::uint8_t {
    Top = 0,
    Bottom = 1,
    Left = 2,
    Right = 3
};

struct PlayerCollisionContact {
    double coordinate{};
    std::uint32_t objectId{};
    bool objectCollisionFlag{}; // GameObject +0x384 is nonzero in the original routine.
    std::uintptr_t objectPointer{}; // Actual GameObject* passed as param_2; used by left/right slots.
};

struct PlayerCollisionContactState {
    Vec2 position{};
    Vec2 collisionBoxSize{};
    double topCoordinate{};
    double bottomCoordinate{};
    double leftCoordinate{};
    double rightCoordinate{};
    double gravitySign{1.0};
    bool invertedGravityFlag{}; // PlayerObject +0x997; exact selector used by top/bottom helpers.
    std::uint32_t leftObjectId{};
    std::uint32_t rightObjectId{};
    std::uintptr_t leftObjectPointer{};  // PlayerObject +0x5F8
    std::uintptr_t rightObjectPointer{}; // PlayerObject +0x600
};

struct PlayerCollisionContactCallbacks {
    // Original storeCollision(this, direction, GameObject[+0x384]); the +0x384 value is the dictionary key.
    std::function<void(std::uint8_t direction, std::uint32_t id)> storeCollision;
};

class PlayerCollisionContacts {
public:
    static void updateTop(PlayerCollisionContactState&, const PlayerCollisionContact&,
                          const PlayerCollisionContactCallbacks& = {});
    static void updateBottom(PlayerCollisionContactState&, const PlayerCollisionContact&,
                             const PlayerCollisionContactCallbacks& = {});
    static void updateLeft(PlayerCollisionContactState&, const PlayerCollisionContact&,
                           const PlayerCollisionContactCallbacks& = {});
    static void updateRight(PlayerCollisionContactState&, const PlayerCollisionContact&,
                            const PlayerCollisionContactCallbacks& = {});

    // Numeric direction values 0..3 match the recovered PlayerCollisionDirection ABI.
    static void update(PlayerCollisionContactState&, PlayerCollisionDirection,
                       std::uint32_t objectId,
                       const PlayerCollisionContactCallbacks& = {});

    // The original setYVelocity uses FCVTZS for the integer part, then FRINTA
    // (nearest, ties away from zero) on the fractional part times the scale.
    // The binary scale is 1000.0; it remains explicit for testability.
    static double setYVelocity(double value,
                               double precisionScale = kPlayerVelocityPrecisionScale);
    static double addToYVelocity(double current, double amount,
                                 double precisionScale = kPlayerVelocityPrecisionScale);
};

} // namespace falkana::gameplay
