#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Typed view of the eight byte fields touched by the exact
// PlayerObject::updateJumpVariables() body. These are byte offsets in the
// original object, not inferred semantic member names.
struct Gd22JumpVariableBytes final {
    std::uint8_t at2397 = 0;
    std::uint8_t at2398 = 0;
    std::uint8_t at2401 = 0;
    std::uint8_t at2402 = 0;
    std::uint8_t at2403 = 0;
    std::uint8_t at2404 = 0;
    std::uint8_t at2405 = 0;
    std::uint8_t at2406 = 0;
};

// Exact byte operations from ELF VA 0x0062e528:
// [2401] = [2397], [2402] = [2398], then [2403..2406] = 0.
inline void updateJumpVariableBytes(Gd22JumpVariableBytes& state) noexcept {
    state.at2401 = state.at2397;
    state.at2402 = state.at2398;
    state.at2403 = 0;
    state.at2404 = 0;
    state.at2405 = 0;
    state.at2406 = 0;
}

} // namespace falkana::gameplay
