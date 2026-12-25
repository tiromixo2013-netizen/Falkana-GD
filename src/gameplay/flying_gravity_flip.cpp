#include "falkana/gameplay/flying_gravity_flip.hpp"

namespace falkana::gameplay {

FlyingGravityFlipResult FlyingGravityFlipTransition::apply(
    FlyingGravityFlipState& state,
    const FlyingGravityFlipCallbacks& callbacks) {
    FlyingGravityFlipResult result{};
    if (!state.flag99C || !state.flag95E || !state.flag95D) {
        return result;
    }

    result.applied = true;
    const float priorVelocity = static_cast<float>(state.verticalVelocity);
    const float scaledVelocity = priorVelocity * 0.800000011920929F;
    const double nextVelocity = static_cast<double>(scaledVelocity);
    const bool nextGravityFlipped = !state.gravityFlipped;

    // Original order: clear +0x95E, flipGravity(oldFlip XOR 1, true),
    // setYVelocity(float(+0x978 * 0.8f), reason 10), then optional event 20.
    state.flag95E = false;
    state.gravityFlipped = nextGravityFlipped;
    state.verticalVelocity = nextVelocity;

    if (callbacks.flipGravity) {
        callbacks.flipGravity(nextGravityFlipped, true);
    }
    if (callbacks.setYVelocity) {
        callbacks.setYVelocity(nextVelocity, 10);
    }
    if (state.eventManagerPresent && callbacks.gameEventTriggered) {
        callbacks.gameEventTriggered(20, 0);
        result.eventDispatched = true;
    }
    return result;
}

} // namespace falkana::gameplay
