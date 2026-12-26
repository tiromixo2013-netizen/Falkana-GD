#include "falkana/gameplay/player_special_history.hpp"

namespace falkana::gameplay {

void PlayerSpecialHistoryPort::updateSpecial(
    PlayerSpecialHistoryState& state, float dt,
    std::uint32_t sampleBits) noexcept {
    // Mirrors the original FADD S0,S0,S1 and STR S0,[this,#0xAA8].
    const float accumulated = dt + state.elapsedAccumulator;
    state.elapsedAccumulator = accumulated;

    if (accumulated < kSampleIntervalSeconds) {
        const std::size_t slot =
            static_cast<std::size_t>(state.sampleCounter % kHistoryCapacity);
        state.sampleHistory[slot] = sampleBits;
        return;
    }

    // The ARM64 implementation increments once and subtracts exactly one
    // interval. It deliberately does not loop to catch up after a long dt.
    ++state.sampleCounter;
    state.elapsedAccumulator = accumulated - kSampleIntervalSeconds;

    const std::size_t slot =
        static_cast<std::size_t>(state.sampleCounter % kHistoryCapacity);
    state.sampleHistory[slot] = sampleBits;
}

} // namespace falkana::gameplay
