#include "falkana/gameplay/player_special_history.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>

using namespace falkana::gameplay;

int main() {
    PlayerSpecialHistoryState state{};

    // Below 0.01 seconds: write at the current counter slot, without
    // advancing the counter or consuming the interval.
    PlayerSpecialHistoryPort::updateSpecial(state, 0.004f, 0x3f800001U);
    assert(state.sampleCounter == 0U);
    assert(std::abs(state.elapsedAccumulator - 0.004f) < 1.0e-7f);
    assert(state.sampleHistory[0] == 0x3f800001U);

    // Crossing the interval advances exactly one slot and subtracts once.
    PlayerSpecialHistoryPort::updateSpecial(state, 0.007f, 0x80000000U);
    assert(state.sampleCounter == 1U);
    assert(state.sampleHistory[1] == 0x80000000U);
    assert(std::abs(state.elapsedAccumulator - 0.001f) < 2.0e-7f);

    // Equality is in the advancing branch because the original condition is
    // accumulated < 0.01f (AArch64 B.GE takes the other path).
    state.elapsedAccumulator = 0.0f;
    PlayerSpecialHistoryPort::updateSpecial(
        state, PlayerSpecialHistoryPort::kSampleIntervalSeconds, 0x7fc01234U);
    assert(state.sampleCounter == 2U);
    assert(state.sampleHistory[2] == 0x7fc01234U);
    assert(state.elapsedAccumulator == 0.0f);

    // A long frame consumes only one interval per call; there is no while-loop.
    PlayerSpecialHistoryPort::updateSpecial(state, 0.025f, 0x12345678U);
    assert(state.sampleCounter == 3U);
    assert(state.sampleHistory[3] == 0x12345678U);
    assert(std::abs(state.elapsedAccumulator - 0.015f) < 2.0e-7f);

    // The next call consumes the remaining interval, still only once.
    PlayerSpecialHistoryPort::updateSpecial(state, 0.0f, 0x87654321U);
    assert(state.sampleCounter == 4U);
    assert(state.sampleHistory[4] == 0x87654321U);
    assert(std::abs(state.elapsedAccumulator - 0.005f) < 2.0e-7f);

    // Circular buffer wraps at 200 and stores at the incremented index.
    state.sampleCounter = 199U;
    state.elapsedAccumulator = 0.0f;
    PlayerSpecialHistoryPort::updateSpecial(
        state, PlayerSpecialHistoryPort::kSampleIntervalSeconds, 0xdeadbeefU);
    assert(state.sampleCounter == 200U);
    assert(state.sampleHistory[0] == 0xdeadbeefU);

    // Below threshold at counter 200 writes slot zero without incrementing.
    state.elapsedAccumulator = 0.0f;
    PlayerSpecialHistoryPort::updateSpecial(state, 0.001f, 0xa5a5a5a5U);
    assert(state.sampleCounter == 200U);
    assert(state.sampleHistory[0] == 0xa5a5a5a5U);
}
