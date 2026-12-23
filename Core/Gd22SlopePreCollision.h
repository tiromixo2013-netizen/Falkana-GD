#pragma once

#include "ObjectCollision.h"

namespace falkana::gameplay {

struct Gd22SlopePreCollisionInput final {
    Rect slopeBounds{};
    Rect playerBounds{};
    Vec2 playerPosition{};
    Vec2 slopeRealPosition{};
    Vec2 slopeLastPosition{};
    double playerSpeed{0.0};
    double speedMultiplier{1.0};
    double deltaTime{0.0};
    bool sameSlopeCollisionId{false};
    bool wallLeft{false};
    bool floorTop{false};
    bool slopeUphill{false};
    bool playerGoingLeft{false};
    bool platformer{false};
    bool onSlope{false};
    bool wasOnSlope{false};
    bool sideways{false};
    bool hasCurrentPotentialSlope{false};
    double slopePositionX{0.0};
    double currentPotentialSlopeX{0.0};
    bool currentPotentialSlopeUphill{false};
    bool currentPotentialSlopeFloorTop{false};
};

struct Gd22SlopePreCollisionResult final {
    bool sideCollided{false};
    bool requestBaseCollision{false};
    bool selectAsPotentialSlope{false};
    bool allowSlopeResponse{false};
    bool usedPlatformerEdgeInset{false};
};

// Geometry/selection portion of PlayerObject::preSlopeCollision.
// The caller must execute the native-equivalent base collision response when
// requestBaseCollision is true; this helper never mutates player/game objects.
class Gd22SlopePreCollision final {
public:
    static Gd22SlopePreCollisionResult evaluate(
        const Gd22SlopePreCollisionInput& input) noexcept;
};

} // namespace falkana::gameplay
