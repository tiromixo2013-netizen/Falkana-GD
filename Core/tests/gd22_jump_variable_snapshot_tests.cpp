#include "Gd22JumpVariableSnapshot.h"

#include <cassert>
#include <cstdint>

int main() {
    using falkana::gameplay::Gd22JumpVariableBytes;
    using falkana::gameplay::updateJumpVariableBytes;

    Gd22JumpVariableBytes state{};
    state.at2397 = 0xA5;
    state.at2398 = 0x7F;
    state.at2401 = 0x11;
    state.at2402 = 0x22;
    state.at2403 = 0x33;
    state.at2404 = 0x44;
    state.at2405 = 0x55;
    state.at2406 = 0x66;

    updateJumpVariableBytes(state);

    assert(state.at2401 == 0xA5);
    assert(state.at2402 == 0x7F);
    assert(state.at2403 == 0);
    assert(state.at2404 == 0);
    assert(state.at2405 == 0);
    assert(state.at2406 == 0);

    // Source bytes are read, not modified by this original routine.
    assert(state.at2397 == 0xA5);
    assert(state.at2398 == 0x7F);

    // Repeated invocation remains deterministic.
    updateJumpVariableBytes(state);
    assert(state.at2401 == 0xA5);
    assert(state.at2402 == 0x7F);
    return 0;
}
