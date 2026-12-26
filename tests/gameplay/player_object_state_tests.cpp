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
    assert(std::abs(force.platformerXVelocity - 5.0) < 1.0e-6);

    PlayerObjectStatePort::updateStaticForce(force, 0.0f, 0.0f, false);
    assert(!force.isVelocityUncapped);
    assert(force.yVelocity == 0.0);
    assert(force.platformerXVelocity == 0.0);
    assert(!force.affectedByForces);

    PlayerObjectTransientState transient;
    transient.noAutoJumpTimer = 4;
    transient.allowDartSlideTimer = 3;
    transient.flipBlockTimer = 2;
    transient.allowHeadHitTimer = 1;
    transient.groundHitTimer = 8;
    transient.boostXTimer = 7;
    transient.boostYTimer = 6;
    transient.maybeStateForce2 = 5;
    transient.scaleChangeTimer = 9;
    transient.forceTimer = 2;
    transient.forceVector = {12.0f, -6.0f};
    transient.activeForceIDs = {10, 20, 30};

    PlayerObjectStatePort::updateStateVariables(transient);
    assert(transient.noAutoJumpTimer == 3);
    assert(transient.allowDartSlideTimer == 2);
    assert(transient.flipBlockTimer == 1);
    assert(transient.allowHeadHitTimer == 0);
    assert(transient.groundHitTimer == 7);
    assert(transient.boostXTimer == 6);
    assert(transient.boostYTimer == 5);
    assert(transient.maybeStateForce2 == 4);
    assert(transient.scaleChangeTimer == 8);
    assert(transient.forceTimer == 1);
    assert(transient.forceVector.x == 0.0f && transient.forceVector.y == 0.0f);
    assert(transient.activeForceIDs.empty());

    transient.noAutoJumpTimer = 10;
    transient.allowDartSlideTimer = 9;
    transient.flipBlockTimer = 8;
    transient.allowHeadHitTimer = 7;
    transient.groundHitTimer = 6;
    transient.boostXTimer = 5;
    transient.boostYTimer = 4;
    transient.maybeStateForce2 = 3;
    transient.scaleChangeTimer = 2;
    transient.forceTimer = 1;
    transient.forceVector = {4.0f, 5.0f};
    transient.activeForceIDs = {1, 2};
    PlayerObjectStatePort::resetStateVariables(transient);
    assert(transient.noAutoJumpTimer == 0);
    assert(transient.allowDartSlideTimer == 0);
    assert(transient.flipBlockTimer == 0);
    assert(transient.allowHeadHitTimer == 0);
    assert(transient.groundHitTimer == 0);
    assert(transient.boostXTimer == 0);
    assert(transient.boostYTimer == 0);
    assert(transient.maybeStateForce2 == 0);
    assert(transient.scaleChangeTimer == 0);
    assert(transient.forceTimer == 0);
    assert(transient.forceVector.x == 0.0f && transient.forceVector.y == 0.0f);
    assert(transient.activeForceIDs.empty());
}
