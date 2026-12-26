#include "falkana/gameplay/player_pre_collision.hpp"

namespace falkana::gameplay {

void PlayerPreCollision::run(
    PlayerPreCollisionState& state,
    const PlayerPreCollisionCallbacks& callbacks) {
    // Exact opening writes from Android64 PlayerObject::preCollision.
    state.previousGrounded = state.grounded;
    state.field820 = false;
    state.field989 = state.field988;
    state.field988 = false;
    state.contactCoordinates.fill(0.0);

    if (state.grounded && !state.fieldB29 && !state.fieldB2A &&
        state.fieldB0C > 0) {
        state.fieldB0C = 0;
        state.fieldB10 = state.fieldA70;
    }

    // Preserve the original two-branch toggle/clear behavior.
    if (!state.field659) {
        state.field659 = true;
    } else {
        state.rememberedObject = 0;
    }

    if (state.transientNodeHead != 0 && callbacks.releaseTransientNodes) {
        callbacks.releaseTransientNodes(state.transientNodeHead);
    }
    if (callbacks.clearCollisionPointerArray) {
        callbacks.clearCollisionPointerArray(
            state.collisionPointerArray, state.collisionPointerCount);
    }
    state.transientNodeTailOrState = 0;
    state.transientNodeHead = 0;

    const auto reinsert = [&](std::uintptr_t object) {
        if (object == 0 || !callbacks.readCollisionKey ||
            !callbacks.insertRememberedObject) return;
        callbacks.insertRememberedObject(
            callbacks.readCollisionKey(object), object);
    };
    reinsert(state.rememberedObject);
    reinsert(state.secondaryRememberedObject);
}

} // namespace falkana::gameplay
