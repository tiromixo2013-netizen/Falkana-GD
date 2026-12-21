#include "PlayerMotionKernel.h"

#include <cmath>

static bool near(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

int main() {
    using namespace falkana::gameplay;

    PlayerMotionState cube{};
    cube.onGround = true;
    cube.holding = true;
    PlayerMotionKernel::updateJump(cube, 0.015);
    if (cube.onGround || !cube.rising || cube.verticalVelocity <= 0.0) return 1;

    PlayerMotionState ball{};
    ball.mode = PlayerMode::Ball;
    ball.onGround = true;
    ball.holding = true;
    PlayerMotionKernel::updateJump(ball, 0.015);
    if (!ball.gravityFlipped || ball.onGround || ball.holding ||
        ball.verticalVelocity <= 0.0 || ball.verticalVelocity >= ball.jumpHeight) return 2;

    PlayerMotionState ship{};
    ship.mode = PlayerMode::Ship;
    ship.holding = true;
    PlayerMotionKernel::updateJump(ship, 0.015);
    if (ship.verticalVelocity <= 0.0) return 3;

    PlayerMotionState flipped{};
    flipped.verticalVelocity = 10.0;
    PlayerMotionKernel::setGravityFlipped(flipped, true);
    if (!flipped.gravityFlipped || !near(flipped.verticalVelocity, 5.0)) return 4;
    return 0;
}
