#include "falkana/gameplay/player_jump_velocity.hpp"

#include "falkana/gameplay/player_collision_contacts.hpp"

namespace falkana::gameplay {

double PlayerJumpVelocityMath::addScaledNegativeDelta(
    double currentVerticalVelocity,
    const PlayerJumpVelocityStep& step,
    double precisionScale) {
    float scaled = step.scaleRegisterS8 * step.frameDeltaS11;
    scaled = scaled * static_cast<float>(step.flipMod);
    scaled = scaled * step.branchScaleS10;
    const float negativeDelta = -scaled;

    return PlayerCollisionContacts::addToYVelocity(
        currentVerticalVelocity,
        static_cast<double>(negativeDelta),
        precisionScale);
}

} // namespace falkana::gameplay
