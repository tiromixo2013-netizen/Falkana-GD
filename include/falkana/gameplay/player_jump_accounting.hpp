#pragma once

#include <functional>

namespace falkana::gameplay {

struct PlayerJumpAccountingState {
    bool playLayerAccountingEnabled{}; // PlayerObject +0x7C4
    bool hasIncrementedJumps{};         // PlayerObject +0xA58
};

struct PlayerJumpAccountingCallbacks {
    std::function<void()> incrementPlayLayerJumps;
};

class PlayerJumpAccounting {
public:
    // Exact wrapper behavior from PlayerObject::incrementJumps at Ghidra 0x00722CDC.
    static void increment(
        PlayerJumpAccountingState& state,
        const PlayerJumpAccountingCallbacks& callbacks);
};

} // namespace falkana::gameplay
