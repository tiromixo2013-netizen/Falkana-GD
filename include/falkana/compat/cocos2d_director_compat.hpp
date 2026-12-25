#pragma once

// Explicit source-level adapters for the subset of CCDirector screen metrics
// observed in Geometry Dash 2.2081. This does not emulate Cocos scene-stack,
// timing, projection, or input-dispatch semantics.

#include "falkana/compat/cocos2d_types.hpp"

namespace cocos2d::compat {

inline CCDirector* sharedDirector() {
    return CCDirector::getInstance();
}

// Axmol exposes the render-view canvas as Vec2; Cocos exposes CCSize.
inline CCSize getWinSize(const CCDirector& director) {
    const auto& canvas = director.getCanvasSize();
    return CCSize{canvas.x, canvas.y};
}

inline CCSize getWinSizeInPixels(const CCDirector& director) {
    const auto pixels = director.getCanvasSizeInPixels();
    return CCSize{pixels.x, pixels.y};
}

inline CCSize getVisibleSize(const CCDirector& director) {
    const auto visible = director.getVisibleSize();
    return CCSize{visible.x, visible.y};
}

inline CCPoint getVisibleOrigin(const CCDirector& director) {
    return director.getVisibleOrigin();
}

} // namespace cocos2d::compat
