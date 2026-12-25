#include "falkana/gameplay/player_jump_activation.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    PlayerJumpActivationState state{};
    state.activationPriority = 2U;
    state.activationThreshold = 2U;
    state.flag9E4 = true;
    state.flag999 = true;
    state.flag95E = true;
    state.flag974 = true;
    state.jumpTimer810 = 9.5;
    state.counterB0C = 3U;
    state.timeA70 = 42.25;
    state.timeB10 = -1.0;
    state.jumpCounter968 = 0x1D5U;
    state.jumpCounter96C = 0x100U;

    const auto result = PlayerJumpActivationTransition::apply(state);
    assert(result.activated);
    assert(result.sentinelD5);
    assert(result.jumpCounterDifference == 0xD5U);
    assert(result.resetCounterB0C);
    assert(!state.flag9E4);
    assert(state.flag9F4);
    assert(!state.flag999);
    assert(!state.flag95E);
    assert(!state.flag974);
    assert(state.flag92A);
    assert(state.jumpTimer810 == 0.0);
    assert(state.counterB0C == 0U);
    assert(state.timeB10 == state.timeA70);

    PlayerJumpActivationState blockedBy9BC{};
    blockedBy9BC.flag9BC = true;
    blockedBy9BC.activationPriority = 10U;
    blockedBy9BC.activationThreshold = 1U;
    assert(!PlayerJumpActivationTransition::apply(blockedBy9BC).activated);

    PlayerJumpActivationState blockedByPriority{};
    blockedByPriority.activationPriority = 1U;
    blockedByPriority.activationThreshold = 2U;
    assert(!PlayerJumpActivationTransition::apply(blockedByPriority).activated);

    PlayerJumpActivationState keepCounter{};
    keepCounter.activationPriority = 1U;
    keepCounter.activationThreshold = 1U;
    keepCounter.flagB2A = true;
    keepCounter.counterB0C = 7U;
    keepCounter.timeA70 = 99.0;
    keepCounter.timeB10 = 11.0;
    const auto keepResult = PlayerJumpActivationTransition::apply(keepCounter);
    assert(keepResult.activated);
    assert(!keepResult.resetCounterB0C);
    assert(keepCounter.counterB0C == 7U);
    assert(keepCounter.timeB10 == 11.0);
    assert(!keepResult.sentinelD5);

    return 0;
}
