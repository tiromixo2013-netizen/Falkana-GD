#pragma once

#include <array>
#include <cstdint>

namespace falkana::gameplay {

// Exact-width mirror of the ten 32-bit fields decremented by the original
// PlayerObject::updateStateVariables() at the listed byte offsets.
// Offsets are retained as identifiers; semantic field names are not inferred.
struct Gd22CountdownFields final {
    static constexpr std::array<std::uint32_t, 10> offsets{
        2884, 2888, 2896, 2892, 2732, 2740, 2744, 2748, 2752, 2904
    };
    std::array<std::uint32_t, offsets.size()> values{};
};

// The original routine performs an unconditional 32-bit subtract-one/store
// for each field. Unsigned arithmetic models the exact modulo-2^32 bit result.
inline void decrementGd22CountdownFields(Gd22CountdownFields& fields) noexcept {
    for (auto& value : fields.values) {
        value -= std::uint32_t{1};
    }
}

// Scalar reset subset observed in PlayerObject::resetStateVariables().
// Container/tree cleanup performed by the full original function is not
// represented here and must remain a separate port.
inline void resetGd22CountdownFields(Gd22CountdownFields& fields) noexcept {
    fields.values.fill(0);
}

} // namespace falkana::gameplay
