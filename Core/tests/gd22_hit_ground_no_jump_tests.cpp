#include "Gd22HitGroundNoJump.h"

#include <cassert>
#include <cstdint>
#include <stdexcept>

int main() {
    using namespace falkana::gameplay;

    Gd22HitGroundNoJumpState state{1, 2, 0x1122334455667788ULL};
    bool called = false;
    bool received = true;

    const bool dispatched = gd22HitGroundNoJump(
        state, false, [&](bool notFlipped) {
            called = true;
            received = notFlipped;
            state.byte2457 = 9;
            state.byte2532 = 8;
            state.value2536 = 7;
        });

    assert(dispatched && called && !received);
    assert(state.byte2457 == 1);
    assert(state.byte2532 == 2);
    assert(state.value2536 == 0x1122334455667788ULL);

    bool threw = false;
    try {
        gd22HitGroundNoJump(state, true, [&](bool) {
            state.byte2457 = 99;
            throw std::runtime_error("test");
        });
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    assert(state.byte2457 == 1);

    assert(!gd22HitGroundNoJump(state, false, {}));
    return 0;
}
