#include "falkana/gameplay/player_object_state.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    PlayerObjectForceState force;
    force.isPlatformer = true;
    PlayerObjectStatePort::updatePlayerForce(force, {3.0f, -4.0f}, false);
    assert(force.isVelocityUncapped);
    assert(force.yVelocity == -4.0);
    assert(force.platformerXVelocity == 3.0);
    assert(force.affectedByForces);

    PlayerObjectStatePort::updatePlayerForce(force, {2.0f, 1.5f}, true);
    assert(force.yVelocity == -2.5);
    assert(force.platformerXVelocity == 5.0);
    assert(force.affectedByForces);

    force.isSideways = true;
    PlayerObjectStatePort::updateStaticForce(force, 0.0f, 10.0f, false);
    assert(std::abs(force.yVelocity - 10.0) < 1.0e-6);
    assert(std::abs(force.platformerXVelocity - 0.0) < 1.0e-6);

    PlayerObjectStatePort::updateStaticForce(force, 0.0f, 0.0f, false);
    assert(!force.isVelocityUncapped);
    assert(force.yVelocity == 0.0);
    assert(force.platformerXVelocity == 0.0);
    assert(!force.affectedByForces);

    PlayerObjectTransientState transient;
    transient.stateNoAutoJump = 4;
    transient.stateDartSlide = 3;
    transient.stateFlipGravity = 2;
    transient.stateHitHead = 1;
    transient.stateOnGround = 8;
    transient.stateBoostX = 7;
    transient.stateBoostY = 6;
    transient.maybeStateForce2 = 5;
    transient.stateScale = 9;
    transient.stateForce = 2;
    transient.stateForceVector = {12.0f, -6.0f};
    transient.jumpPadRelated = {{10, true}, {20, false}, {30, true}};

    PlayerObjectStatePort::updateStateVariables(transient);
    assert(transient.stateNoAutoJump == 3);
    assert(transient.stateDartSlide == 2);
    assert(transient.stateFlipGravity == 1);
    assert(transient.stateHitHead == 0);
    assert(transient.stateOnGround == 7);
    assert(transient.stateBoostX == 6);
    assert(transient.stateBoostY == 5);
    assert(transient.maybeStateForce2 == 4);
    assert(transient.stateScale == 8);
    assert(transient.stateForce == 1);
    assert(transient.stateForceVector.x == 0.0f && transient.stateForceVector.y == 0.0f);
    assert(transient.jumpPadRelated.empty());

    transient.stateNoAutoJump = 10;
    transient.stateDartSlide = 9;
    transient.stateFlipGravity = 8;
    transient.stateHitHead = 7;
    transient.stateOnGround = 6;
    transient.stateBoostX = 5;
    transient.stateBoostY = 4;
    transient.maybeStateForce2 = 3;
    transient.stateScale = 2;
    transient.stateForce = 1;
    transient.stateForceVector = {4.0f, 5.0f};
    transient.jumpPadRelated = {{1, true}, {2, false}};
    PlayerObjectStatePort::resetStateVariables(transient);
    assert(transient.stateNoAutoJump == 0);
    assert(transient.stateDartSlide == 0);
    assert(transient.stateFlipGravity == 0);
    assert(transient.stateHitHead == 0);
    assert(transient.stateOnGround == 0);
    assert(transient.stateBoostX == 0);
    assert(transient.stateBoostY == 0);
    assert(transient.maybeStateForce2 == 0);
    assert(transient.stateScale == 0);
    assert(transient.stateForce == 0);
    assert(transient.stateForceVector.x == 0.0f && transient.stateForceVector.y == 0.0f);
    assert(transient.jumpPadRelated.empty());
}
