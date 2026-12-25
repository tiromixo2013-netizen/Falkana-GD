#pragma once

// Source-level compatibility helpers for common cocos2d-x 2.x vector calls.
// Storage and arithmetic are provided by Axmol's real ax::Vec2 implementation.

#include "falkana/compat/cocos2d_types.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace cocos2d {

inline CCPoint ccp(float x, float y) noexcept { return CCPoint{x, y}; }
inline CCSize CCSizeMake(float width, float height) noexcept { return CCSize{width, height}; }
inline CCRect CCRectMake(float x, float y, float width, float height) noexcept {
    return CCRect{x, y, width, height};
}

inline float ccpLength(const CCPoint& p) noexcept { return p.getLength(); }
inline float ccpDistance(const CCPoint& a, const CCPoint& b) noexcept {
    return a.getDistance(b);
}
inline CCPoint ccpNormalize(const CCPoint& p) noexcept { return p.getNormalized(); }
inline CCPoint ccpLerp(const CCPoint& a, const CCPoint& b, float alpha) noexcept {
    return a.lerp(b, alpha);
}
inline CCPoint ccpCompMult(const CCPoint& a, const CCPoint& b) noexcept {
    return CCPoint{a.x * b.x, a.y * b.y};
}
inline CCPoint ccpForAngle(float radians) noexcept {
    return CCPoint{std::cos(radians), std::sin(radians)};
}
inline float ccpToAngle(const CCPoint& p) noexcept { return p.getAngle(); }
inline CCPoint ccpRotateByAngle(const CCPoint& point, const CCPoint& pivot,
                                float radians) noexcept {
    return point.rotateByAngle(pivot, radians);
}
inline CCPoint ccpClamp(const CCPoint& value, const CCPoint& minimum,
                        const CCPoint& maximum) noexcept {
    return CCPoint{std::clamp(value.x, minimum.x, maximum.x),
                   std::clamp(value.y, minimum.y, maximum.y)};
}
inline bool ccpFuzzyEqual(const CCPoint& a, const CCPoint& b,
                          float variance) noexcept {
    return std::fabs(a.x - b.x) < variance &&
           std::fabs(a.y - b.y) < variance;
}
inline float ccpAngle(const CCPoint& a, const CCPoint& b) noexcept {
    return std::atan2(a.y - b.y, a.x - b.x);
}
inline float ccpAngleSigned(const CCPoint& a, const CCPoint& b) noexcept {
    const float cross = a.x * b.y - a.y * b.x;
    const float dot = a.x * b.x + a.y * b.y;
    return std::atan2(cross, dot);
}
inline CCPoint CCPointFromString(const char* value) {
    if (!value) return CCPoint{};
    float x = 0.0f, y = 0.0f;
    if (std::sscanf(value, "{%f,%f}", &x, &y) != 2 &&
        std::sscanf(value, "{%f, %f}", &x, &y) != 2) {
        return CCPoint::ZERO;
    }
    return CCPoint{x, y};
}

} // namespace cocos2d
