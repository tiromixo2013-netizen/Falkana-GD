#pragma once

#include "axmol/math/Color.h"
#include "axmol/math/Vec2.h"

#include <cstdint>

namespace falkana::compat {

// A decoded snapshot of one original Cocos CCNode's presentation state.
// Values are copied from verified original accessors/fields by the caller;
// this structure never reads guessed offsets from the original ELF object.
struct CocosNodeState final {
    ax::Vec2 position{};
    ax::Vec2 anchorPoint{0.5f, 0.5f};
    ax::Vec2 contentSize{};
    ax::Color32 color{255, 255, 255, 255};
    float rotation{0.0f};
    float scaleX{1.0f};
    float scaleY{1.0f};
    float skewX{0.0f};
    float skewY{0.0f};
    int localZOrder{0};
    int tag{0};
    std::uint8_t opacity{255};
    bool visible{true};
    bool cascadeColor{false};
    bool cascadeOpacity{false};
    bool ignoreAnchorPointForPosition{false};
};

} // namespace falkana::compat
