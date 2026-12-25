#pragma once

// Action helpers for the subset of Cocos calls observed in the recovered
// Geometry Dash 2.2081 decompilation. Selector-based Cocos callbacks require
// per-call-site conversion to an explicit callable; they are not ABI aliases.

#include "falkana/compat/cocos2d_types.hpp"

#include <functional>

namespace cocos2d::compat {

inline CCFiniteTimeAction* createCallFunc(std::function<void()> callback) {
    return CCCallFunc::create(callback);
}

inline CCFiniteTimeAction* createDelay(float seconds) {
    return CCDelayTime::create(seconds);
}

inline CCAction* createSequence(CCFiniteTimeAction* first,
                                CCFiniteTimeAction* second) {
    return CCSequence::createWithTwoActions(first, second);
}

} // namespace cocos2d::compat
