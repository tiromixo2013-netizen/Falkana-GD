#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Typed state for the updateJump activation block at Ghidra 0x0073565C.
// Raw offsets are retained in member names until broader field mapping is proven.
struct PlayerJumpActivationState {
    bool flag9BC{};          // +0x9BC
    bool flagB2A{};          // +0xB2A
    bool flag9E4{true};      // +0x9E4
    bool flag9F4{};          // +0x9F4
    bool flag999{};          // +0x999
    bool flag95E{};          // +0x95E
    bool flag974{};          // +0x974
    bool flag92A{};          // +0x92A
    std::uint32_t activationPriority{}; // w21, prepared by preceding branch logic
    std::uint32_t activationThreshold{}; // +0xB40
    std::uint32_t counterB0C{}; // +0xB0C
    double timeA70{};        // +0xA70, copied bit-for-bit to +0xB10
    double timeB10{};        // +0xB10
    std::uint32_t jumpCounter968{}; // +0x968
    std::uint32_t jumpCounter96C{}; // +0x96C
    double jumpTimer810{};   // +0x810
};

struct PlayerJumpActivationResult {
    bool activated{};
    bool sentinelD5{};
    std::uint32_t jumpCounterDifference{};
    bool resetCounterB0C{};
};

class PlayerJumpActivationTransition {
public:
    // Reproduces the guard at 0x00735648 and the state-reset block
    // 0x0073565C–0x0073569C. Earlier branch calculations supply activationPriority.
    static PlayerJumpActivationResult apply(PlayerJumpActivationState& state) noexcept;
};

} // namespace falkana::gameplay
