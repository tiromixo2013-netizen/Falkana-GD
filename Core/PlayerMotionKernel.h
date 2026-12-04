#pragma once

#include "PlayerMode.h"

namespace falkana::gameplay {
struct PlayerMotionState {
 PlayerMode mode{PlayerMode::Cube};
 double verticalVelocity{0.0}, gravity{0.958199}, jumpHeight{11.180032};
 bool mini{false}, onGround{false}, gravityFlipped{false}, rising{false}, holding{false}, justHeld{false};
};
class PlayerMotionKernel final {
public:
 static void updateJump(PlayerMotionState&, double dt) noexcept;
 static void setGravityFlipped(PlayerMotionState&, bool) noexcept;
 static void hitGround(PlayerMotionState&) noexcept;
 static void propell(PlayerMotionState&, double force, double vehicleSize=1.0) noexcept;
};
}
