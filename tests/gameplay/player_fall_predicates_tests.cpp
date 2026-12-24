#include "falkana/gameplay/player_fall_predicates.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    PlayerFallState state;
    state.verticalVelocity = 5.0;
    assert(PlayerFallPredicates::isFalling(state, 6.0F));
    assert(!PlayerFallPredicates::isFalling(state, 5.0F));

    state.gravityFlipped = true;
    state.verticalVelocity = -5.0;
    assert(-6.0F < state.verticalVelocity);
    assert(PlayerFallPredicates::isFalling(state, 6.0F));
    assert(!PlayerFallPredicates::isFalling(state, 5.0F));

    state = {};
    state.fallingExtent = 3.0;
    state.verticalVelocity = 5.0;
    assert(PlayerFallPredicates::isFallingBugged(state));
    state.verticalVelocity = 6.0;
    assert(!PlayerFallPredicates::isFallingBugged(state));

    state.invertExtent = true;
    state.verticalVelocity = -7.0;
    assert(PlayerFallPredicates::isFallingBugged(state));
    state.verticalVelocity = -6.0;
    assert(!PlayerFallPredicates::isFallingBugged(state));

    state = {};
    state.fallingExtent = 3.0;
    state.collisionAwareThreshold = true;
    state.gravityFlipped = true;
    state.verticalVelocity = -5.0;
    assert(PlayerFallPredicates::isFallingBugged(state));
    state.verticalVelocity = -6.0;
    assert(!PlayerFallPredicates::isFallingBugged(state));

    state = {};
    state.fallingExtent = 3.0;
    state.collisionAwareThreshold = true;
    state.verticalVelocity = 5.0;
    assert(PlayerFallPredicates::isFallingBugged(state));
    state.verticalVelocity = 6.0;
    assert(!PlayerFallPredicates::isFallingBugged(state));
}
