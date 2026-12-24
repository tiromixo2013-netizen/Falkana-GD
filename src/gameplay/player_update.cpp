#include "falkana/gameplay/player_update.hpp"
#include <cmath>

namespace falkana::gameplay {

void PlayerUpdatePort::update(PlayerState& player, float frameDelta,
                              const PlayerUpdatePortCallbacks& cb) {
    if (cb.skipUpdate || !std::isfinite(frameDelta) || frameDelta <= 0.0f)
        return;

    // PlayerObject::update captures its prior position and clears per-frame movement.
    player.previousPosition = player.position;
    player.frameDisplacement = {};

    const float scaledDelta = frameDelta * cb.deltaScaleConstant;
    if (cb.updateJump)
        cb.updateJump(player, scaledDelta);

    // Original contains mode/flag-dependent acceleration and velocity handling.
    // Kept injectable until all DAT constants and player fields are mapped.
    if (cb.applyVerticalPhysics)
        cb.applyVerticalPhysics(player, scaledDelta);

    if (cb.runMoveUpdate && cb.updateMove)
        cb.updateMove(player, scaledDelta);

    // Original horizontal displacement uses getCurrentXVelocity() * frameDelta,
    // then applies flip/dash/time-modifier branches. The callback owns those branches.
    const Vec2 delta = cb.calculatePositionDelta
        ? cb.calculatePositionDelta(player, frameDelta)
        : Vec2{player.velocity.x * frameDelta, player.velocity.y * frameDelta};
    player.position = player.position + delta;
    player.frameDisplacement = player.position - player.previousPosition;

    if (cb.updateJumpVariables)
        cb.updateJumpVariables(player);
    if (cb.updateStateVariables)
        cb.updateStateVariables(player);
}

} // namespace falkana::gameplay
