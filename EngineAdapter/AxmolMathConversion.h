#pragma once

// Explicit value conversions between Falkana's engine-neutral gameplay math
// and the pinned Axmol math types. Keep this header in EngineAdapter: Core
// must not depend on Axmol headers or float-based renderer types.

#include <axmol/math/Rect.h>
#include <axmol/math/Vec2.h>

#include "ObjectCollision.h"

namespace falkana::engine {

[[nodiscard]] inline ax::Vec2 toAxmol(const gameplay::Vec2& value) noexcept {
    // Axmol Vec2 is float-based; this is an intentional precision narrowing.
    return {static_cast<float>(value.x), static_cast<float>(value.y)};
}

[[nodiscard]] inline gameplay::Vec2 fromAxmol(const ax::Vec2& value) noexcept {
    return {static_cast<double>(value.x), static_cast<double>(value.y)};
}

[[nodiscard]] inline ax::Rect toAxmol(const gameplay::Rect& value) noexcept {
    ax::Rect result;
    result.origin = toAxmol(gameplay::Vec2{value.x, value.y});
    result.size = toAxmol(gameplay::Vec2{value.width, value.height});
    return result;
}

[[nodiscard]] inline gameplay::Rect fromAxmol(const ax::Rect& value) noexcept {
    const auto origin = fromAxmol(value.origin);
    const auto size = fromAxmol(value.size);
    return {origin.x, origin.y, size.x, size.y};
}

} // namespace falkana::engine
