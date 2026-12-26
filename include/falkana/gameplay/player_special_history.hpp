#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::gameplay {

// Logical state for the verified Geometry Dash 2.2081
// PlayerObject::updateSpecial(float) routine.
//
// Keep the sampled field as raw bits: the original ARM64 body performs a
// 32-bit load from PlayerObject +0x50 and copies those bits into the history
// buffer at +0xA90. This avoids assigning an unverified semantic name to the
// inherited field while preserving NaN/signed-zero payloads exactly.
struct PlayerSpecialHistoryState {
    float elapsedAccumulator{}; // PlayerObject +0xAA8
    std::uint32_t sampleCounter{}; // PlayerObject +0xA8C
    std::array<std::uint32_t, 200> sampleHistory{}; // PlayerObject +0xA90
};

class PlayerSpecialHistoryPort {
public:
    static constexpr std::size_t kHistoryCapacity = 200;
    static constexpr float kSampleIntervalSeconds = 0.01f;

    // Exact state/update port of the 2.2081 ARM64 method. sampleBits is the
    // 32-bit value loaded from PlayerObject +0x50 by the original routine.
    // The original method advances at most one history slot per call; do not
    // replace the single subtraction with a catch-up loop.
    static void updateSpecial(PlayerSpecialHistoryState& state, float dt,
                              std::uint32_t sampleBits) noexcept;
};

} // namespace falkana::gameplay
