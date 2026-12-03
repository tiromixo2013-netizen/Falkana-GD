#pragma once
namespace falkana::gameplay {
enum class PlayerMode : int { Cube=0, Ship=1, Ball=2, UFO=3, Wave=4, Robot=5, Spider=6, Swing=7 };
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
