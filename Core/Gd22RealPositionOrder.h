#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Geometry Dash 2.2081 ARM64 xCompRealPos uses FCVTZS on the float X
// returned by GameObject::getRealPosition(), then subtracts the two int32
// values for qsort. FCVTZS truncates toward zero for finite, representable
// values. This key is the ordering-equivalent form required by std::sort.
//
// Contract: x must be finite and within the int32_t representable range,
// matching the valid gameplay-coordinate domain expected by the original
// comparator. Keep this helper engine-neutral; adapt ax::Vec2/CCPoint at the
// EngineAdapter boundary.
[[nodiscard]] inline std::int32_t gd22RealPositionSortKey(float x) noexcept {
    return static_cast<std::int32_t>(x);
}

[[nodiscard]] inline bool gd22RealPositionXLess(float lhsX, float rhsX) noexcept {
    return gd22RealPositionSortKey(lhsX) < gd22RealPositionSortKey(rhsX);
}

} // namespace falkana::gameplay
