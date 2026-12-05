#include "Gd22UpdateSpecial.h"
#include "Gd22LivePlayerStateAdapter.h"

#include <cassert>
#include <cstdint>

int main() {
    using namespace falkana::gameplay;

    Gd22UpdateSpecialState state{};
    const std::uint32_t firstPositionBits = 0x41280000u;
    auto first = Gd22UpdateSpecial::apply(state, 0.009f, firstPositionBits);
    assert(!first.advancedHistoryIndex);
    assert(first.writtenIndex == 0);
    assert(state.history[0] == firstPositionBits);
    assert(state.historyIndexA8c == 0);

    const std::uint32_t secondPositionBits = 0xc1200000u;
    auto second = Gd22UpdateSpecial::apply(state, 0.002f, secondPositionBits);
    assert(second.advancedHistoryIndex);
    assert(second.writtenIndex == 1);
    assert(state.history[1] == secondPositionBits);
    assert(state.historyIndexA8c == 1);
    assert(second.accumulatorAfter > 0.0009f && second.accumulatorAfter < 0.0011f);

    // Native body advances at most once even when a large dt crosses
    // several 10 ms intervals.
    auto largeStep = Gd22UpdateSpecial::apply(state, 0.035f, 0x3f800000u);
    assert(largeStep.advancedHistoryIndex);
    assert(largeStep.writtenIndex == 2);
    assert(state.historyIndexA8c == 2);
    assert(largeStep.accumulatorAfter > 0.025f);

    state.historyIndexA8c = 199;
    state.accumulatorAa8 = 0.009f;
    auto wrapped = Gd22UpdateSpecial::apply(state, 0.002f, 0x40400000u);
    assert(wrapped.advancedHistoryIndex);
    assert(wrapped.writtenIndex == 0);
    assert(state.history[0] == 0x40400000u);
    assert(state.historyIndexA8c == 200);

    Gd22LivePlayerState live{};
    const auto adapted = Gd22LivePlayerStateAdapter::updateSpecial(
        live, 0.01f, 0x3f000000u);
    assert(adapted.advancedHistoryIndex);
    assert(live.specialUpdate.history[1] == 0x3f000000u);
    return 0;
}
