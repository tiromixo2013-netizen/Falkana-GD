#pragma once

#include <cstdint>
#include <functional>

namespace falkana::gameplay {

// Exact state-preservation wrapper from PlayerObject::hitGroundNoJump
// (Geometry Dash 2.2081 Android ARM64 ELF 0x0062d670, 68 bytes).
// Raw offset labels are intentional: semantic field names are not inferred.
struct Gd22HitGroundNoJumpState {
    std::uint8_t byte2457{0}; // PlayerObject +0x999
    std::uint8_t byte2532{0}; // PlayerObject +0x9e4
    std::uint64_t value2536{0}; // PlayerObject +0x9e8
};

using Gd22HitGroundNullObjectCallback = std::function<void(bool)>;

inline bool gd22HitGroundNoJump(
    Gd22HitGroundNoJumpState& state,
    bool notFlipped,
    const Gd22HitGroundNullObjectCallback& hitGroundWithNullObject) {
    if (!hitGroundWithNullObject)
        return false;

    const auto savedByte2457 = state.byte2457;
    const auto savedByte2532 = state.byte2532;
    const auto savedValue2536 = state.value2536;

    struct Restore final {
        Gd22HitGroundNoJumpState& state;
        std::uint8_t byte2457;
        std::uint8_t byte2532;
        std::uint64_t value2536;
        ~Restore() {
            state.byte2457 = byte2457;
            state.byte2532 = byte2532;
            state.value2536 = value2536;
        }
    } restore{state, savedByte2457, savedByte2532, savedValue2536};

    // Native code calls hitGround(this, nullptr, originalBool), then restores
    // exactly these three state fields regardless of the called routine's writes.
    hitGroundWithNullObject(notFlipped);
    return true;
}

} // namespace falkana::gameplay
