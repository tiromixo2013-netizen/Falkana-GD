#include "falkana/gameplay/player_jump_activation.hpp"

namespace falkana::gameplay {

PlayerJumpActivationResult PlayerJumpActivationTransition::apply(
    PlayerJumpActivationState& state) noexcept {
    PlayerJumpActivationResult result{};

    // LDRB +0x9BC; CB(N)Z skips activation when set.
    if (state.flag9BC || state.activationPriority < state.activationThreshold) {
        return result;
    }

    result.activated = true;

    // Exact stores in 0x00735660–0x00735678.
    state.flag9E4 = false;
    state.flag9F4 = true;
    state.flag999 = false;
    state.flag95E = false;
    state.flag974 = false;
    state.jumpTimer810 = 0.0;

    // +0x9BC was proven clear by the guard above. The following branch
    // resets +0xB0C only when +0xB2A is clear and the counter is positive.
    if (!state.flagB2A && state.counterB0C > 0U) {
        state.counterB0C = 0U;
        state.timeB10 = state.timeA70;
        result.resetCounterB0C = true;
    }

    result.jumpCounterDifference = state.jumpCounter968 - state.jumpCounter96C;
    result.sentinelD5 = result.jumpCounterDifference == 0xD5U;
    state.flag92A = true;
    return result;
}

} // namespace falkana::gameplay
