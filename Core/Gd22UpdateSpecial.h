#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::gameplay {

// Exact branch/order port of PlayerObject::updateSpecial(float), ELF
// 0x00622b40, 132 bytes. The native routine treats +0x50 as a 32-bit
// word and copies it unchanged into the 200-entry history buffer.
struct Gd22UpdateSpecialState {
    float accumulatorAa8{0.0f};                // PlayerObject +0xaa8
    std::int32_t historyIndexA8c{0};           // PlayerObject +0xa8c
    std::array<std::uint32_t, 200> history{};  // buffer addressed by +0xa90
};

struct Gd22UpdateSpecialResult {
    std::int32_t writtenIndex{0};
    bool advancedHistoryIndex{false};
    float accumulatorAfter{0.0f};
};

class Gd22UpdateSpecial final {
public:
    static constexpr float kNativeIntervalSeconds = 0.01f;
    static constexpr std::int32_t kHistoryCapacity = 200;

    static Gd22UpdateSpecialResult apply(
        Gd22UpdateSpecialState& state,
        float deltaTime,
        std::uint32_t rawPositionWord50) noexcept {
        // Native ARM64 performs one add, one >= comparison, and at most
        // one subtraction/increment per invocation (not a catch-up loop).
        float accumulated = deltaTime + state.accumulatorAa8;
        const bool advance = accumulated >= kNativeIntervalSeconds;
        if (advance) {
            ++state.historyIndexA8c;
            accumulated -= kNativeIntervalSeconds;
        }
        state.accumulatorAa8 = accumulated;

        // The native signed-magic multiply implements signed index % 200.
        const std::int32_t slot = state.historyIndexA8c % kHistoryCapacity;
        state.history[static_cast<std::size_t>(slot)] = rawPositionWord50;
        return {slot, advance, accumulated};
    }
};

} // namespace falkana::gameplay
