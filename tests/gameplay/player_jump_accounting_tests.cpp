#include "falkana/gameplay/player_jump_accounting.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    int playLayerCalls = 0;
    PlayerJumpAccountingState enabled{.playLayerAccountingEnabled = true};
    PlayerJumpAccountingCallbacks callbacks{
        .incrementPlayLayerJumps = [&playLayerCalls]() { ++playLayerCalls; },
    };

    PlayerJumpAccounting::increment(enabled, callbacks);
    assert(playLayerCalls == 1);
    assert(enabled.hasIncrementedJumps);

    PlayerJumpAccountingState disabled{};
    PlayerJumpAccounting::increment(disabled, callbacks);
    assert(playLayerCalls == 1);
    assert(!disabled.hasIncrementedJumps);

    PlayerJumpAccountingState enabledWithoutAdapter{
        .playLayerAccountingEnabled = true,
    };
    PlayerJumpAccounting::increment(enabledWithoutAdapter, {});
    assert(enabledWithoutAdapter.hasIncrementedJumps);
    return 0;
}
