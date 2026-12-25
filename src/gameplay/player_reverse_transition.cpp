#include "falkana/gameplay/player_reverse_transition.hpp"

namespace falkana::gameplay {

PlayerReverseResult PlayerReverseTransition::apply(
    PlayerReverseState& state, bool newReverse,
    const PlayerReverseCallbacks& callbacks) {
    PlayerReverseResult result{};
    const bool oldReverse = state.reverse99A;
    state.reverse99A = newReverse;
    result.reverseFlagChanged = oldReverse != newReverse;

    if (result.reverseFlagChanged) {
        state.rotationState9A0 = 2U;
        if (state.streakEnabled994) {
            if (callbacks.createFadeOutDartStreak) {
                callbacks.createFadeOutDartStreak();
            }
            result.fadeOutStreakCreated = true;
        }
    }

    // reverseMod() is exactly +1 when +0x99A is clear, otherwise -1.
    const float reverseMod = state.reverse99A ? -1.0F : 1.0F;
    const float directionMod = state.gravityOrReverse99B ? -1.0F : 1.0F;
    result.scaleX = directionMod * reverseMod;

    state.spriteMirror1B9 = newReverse;
    if (callbacks.setSpriteMirror) {
        callbacks.setSpriteMirror(newReverse);
    }
    if (callbacks.setSpriteScaleX) {
        callbacks.setSpriteScaleX(result.scaleX);
    }
    if (callbacks.updatePlayerGlow) {
        callbacks.updatePlayerGlow();
    }
    if (callbacks.updatePlayerArt) {
        callbacks.updatePlayerArt();
    }

    if (state.hasHardStreak950 && result.reverseFlagChanged &&
        state.streakEnabled994) {
        if (callbacks.resetHardStreak) {
            callbacks.resetHardStreak();
        }
        result.hardStreakReset = true;
        if (callbacks.placeStreakPoint) {
            callbacks.placeStreakPoint();
        }
    }

    if (state.ballMode993) {
        if (callbacks.runRotateAction) {
            callbacks.runRotateAction(true, 1);
        }
        result.rotationRequested = true;
    }

    return result;
}

} // namespace falkana::gameplay
