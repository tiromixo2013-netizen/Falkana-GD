#include "TemporalAuxiliaryEncoding.h"

#include <algorithm>
#include <cmath>

namespace falkana::renderdata {
namespace {
std::uint16_t quantizeSigned16(float value, float maxAbs) noexcept {
    const float normalized = std::clamp(value / (2.0f * maxAbs) + 0.5f, 0.0f, 1.0f);
    return static_cast<std::uint16_t>(std::lround(normalized * 65535.0f));
}
float dequantizeSigned16(std::uint16_t value, float maxAbs) noexcept {
    return ((static_cast<float>(value) / 65535.0f) * 2.0f - 1.0f) * maxAbs;
}
} // namespace

RGBA8 encodeMotionRGBA8(float motionX, float motionY, float maxAbsNdc) noexcept {
    if (!std::isfinite(motionX) || !std::isfinite(motionY) ||
        !std::isfinite(maxAbsNdc) || maxAbsNdc <= 0.0f)
        return {0, 0, 0, 0};

    const auto x = quantizeSigned16(std::clamp(motionX, -maxAbsNdc, maxAbsNdc), maxAbsNdc);
    const auto y = quantizeSigned16(std::clamp(motionY, -maxAbsNdc, maxAbsNdc), maxAbsNdc);
    return {
        static_cast<std::uint8_t>(x & 0xffu),
        static_cast<std::uint8_t>((x >> 8u) & 0xffu),
        static_cast<std::uint8_t>(y & 0xffu),
        static_cast<std::uint8_t>((y >> 8u) & 0xffu)
    };
}

bool decodeMotionRGBA8(const RGBA8& packed, float& motionX, float& motionY,
                       float maxAbsNdc) noexcept {
    if (!std::isfinite(maxAbsNdc) || maxAbsNdc <= 0.0f)
        return false;
    const auto x = static_cast<std::uint16_t>(packed[0] | (std::uint16_t(packed[1]) << 8u));
    const auto y = static_cast<std::uint16_t>(packed[2] | (std::uint16_t(packed[3]) << 8u));
    motionX = dequantizeSigned16(x, maxAbsNdc);
    motionY = dequantizeSigned16(y, maxAbsNdc);
    return true;
}

RGBA8 encodeLinearDepthRGBA8(float depth, float nearPlane, float farPlane) noexcept {
    if (!std::isfinite(depth) || !std::isfinite(nearPlane) || !std::isfinite(farPlane) ||
        nearPlane < 0.0f || farPlane <= nearPlane || depth <= 0.0f)
        return {0, 0, 0, 0};

    const float normalized = std::clamp((depth - nearPlane) / (farPlane - nearPlane), 0.0f, 1.0f);
    const auto q = static_cast<std::uint32_t>(std::llround(
        static_cast<double>(normalized) * 16777215.0));
    return {
        static_cast<std::uint8_t>((q >> 16u) & 0xffu),
        static_cast<std::uint8_t>((q >> 8u) & 0xffu),
        static_cast<std::uint8_t>(q & 0xffu),
        255u
    };
}

bool decodeLinearDepthRGBA8(const RGBA8& packed, float nearPlane, float farPlane,
                            float& depth) noexcept {
    if (packed[3] == 0 || !std::isfinite(nearPlane) || !std::isfinite(farPlane) ||
        nearPlane < 0.0f || farPlane <= nearPlane)
        return false;
    const std::uint32_t q = (std::uint32_t(packed[0]) << 16u) |
                            (std::uint32_t(packed[1]) << 8u) |
                             std::uint32_t(packed[2]);
    const float normalized = static_cast<float>(q) / 16777215.0f;
    depth = nearPlane + normalized * (farPlane - nearPlane);
    return true;
}

} // namespace falkana::renderdata
