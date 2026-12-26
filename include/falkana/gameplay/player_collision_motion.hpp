#pragma once

namespace falkana::gameplay {

enum class PlayerCollisionAxis { Horizontal, Vertical };

struct PlayerCollisionToleranceInput {
    bool platformerMode{}; // PlayerObject +0xB40
    bool field989{};       // +0x989
    bool field988{};       // +0x988
    int verticalCounter{}; // +0xAC0
    bool flying{};
    int flipMod{1};
    double extraTolerance{}; // +0x670
};

struct MovingObjectAxisMotionInput {
    PlayerCollisionAxis axis{PlayerCollisionAxis::Vertical}; // +0x99B selects X when set
    double playerAxisPosition{};
    double objectPreviousAxis{};
    double objectCurrentAxis{};
    double scalePositionDelta{};
    double deltaSeconds{};
};

struct MovingObjectAxisMotion {
    PlayerCollisionAxis axis{PlayerCollisionAxis::Vertical};
    double adjustedPreviousAxis{};
    double currentAxis{};
    double relativeVelocity{};
    bool moving{};
    bool velocityValid{};
};

class PlayerCollisionMotion {
public:
    // Exact tolerance selection at the beginning of collidedWithObjectInternal.
    [[nodiscard]] static double verticalTolerance(
        const PlayerCollisionToleranceInput&) noexcept;

    // Exact previous-position adjustment and relative velocity prefix for a
    // moving GameObject, before the function's gravity/mode branch selection.
    [[nodiscard]] static MovingObjectAxisMotion movingObjectAxisMotion(
        const MovingObjectAxisMotionInput&) noexcept;
};

} // namespace falkana::gameplay
