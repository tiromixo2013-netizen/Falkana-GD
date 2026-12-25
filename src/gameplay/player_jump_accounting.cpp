#include "falkana/gameplay/player_jump_accounting.hpp"

namespace falkana::gameplay {

void PlayerJumpAccounting::increment(
    PlayerJumpAccountingState& state,
    const PlayerJumpAccountingCallbacks& callbacks) {
    if (!state.playLayerAccountingEnabled) {
        return;
    }

    if (callbacks.incrementPlayLayerJumps) {
        callbacks.incrementPlayLayerJumps();
    }
    state.hasIncrementedJumps = true;
}

} // namespace falkana::gameplay
