#include "falkana/gameplay/player_jump_velocity.hpp"

#include "falkana/gameplay/player_collision_contacts.hpp"

namespace falkana::gameplay {

double PlayerJumpVelocityMath::addScaledNegativeDelta(
    double currentVerticalVelocity,
    float scaleRegisterS8,
    float frameDeltaS11,
    int flipMod,
    float branchScaleS10,
    double precisionScale) noexcept {
    // Keep each intermediate as float: the original instructions are FMUL S,
    // followed by FNEG S and only then FCVT D before addToYVelocity.
    float scaled = scaleRegisterS8 * frameDeltaS11;
    scaled = scaled * static_cast<float>(flipMod);
    scaled = scaled * branchScaleS10;
    const float negativeDelta = -scaled;

    return PlayerCollisionContacts::addToYVelocity(
        currentVerticalVelocity,
        static_cast<double>(negativeDelta),
        precisionScale);
}

} // namespace falkana::gameplay
