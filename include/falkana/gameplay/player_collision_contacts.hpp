#pragma once

#include "falkana/gameplay/physics.hpp"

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

struct PlayerCollisionContactState {
    Vec2 position{};
    Vec2 collisionBoxSize{};
    double topCoordinate{};
    double bottomCoordinate{};
    double leftCoordinate{};
    double rightCoordinate{};
    double gravitySign{1.0};
    std::uint32_t leftObjectId{};
    std::uint32_t rightObjectId{};
};

struct PlayerCollisionContactCallbacks {
    // Original storeCollision(this, direction) is an engine/game-layer callback.
    std::function<void(std::uint8_t direction)> storeCollision;
};

class PlayerCollisionContacts {
public:
    static void updateTop(PlayerCollisionContactState&, double coordinate,
                          std::uint32_t objectId,
                          const PlayerCollisionContactCallbacks& = {});
    static void updateBottom(PlayerCollisionContactState&, double coordinate,
                             std::uint32_t objectId,
                             const PlayerCollisionContactCallbacks& = {});
    static void updateLeft(PlayerCollisionContactState&, double coordinate,
                           std::uint32_t objectId,
                           const PlayerCollisionContactCallbacks& = {});
    static void updateRight(PlayerCollisionContactState&, double coordinate,
                            std::uint32_t objectId,
                            const PlayerCollisionContactCallbacks& = {});

    // Numeric direction values 0..3 match the recovered PlayerCollisionDirection ABI.
    static void update(PlayerCollisionContactState&, PlayerCollisionDirection,
                       std::uint32_t objectId,
                       const PlayerCollisionContactCallbacks& = {});

    // setYVelocity rounds toward zero at the recovered binary's precision scale.
    // The scale is injected because DAT_00722b00 must be recovered, not guessed.
    static double setYVelocity(double value, double precisionScale);
    static double addToYVelocity(double current, double amount,
                                 double precisionScale);
};

} // namespace falkana::gameplay
