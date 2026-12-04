#pragma once

#include <array>
#include <cstdint>

namespace falkana::renderdata {

using RGBA8 = std::array<std::uint8_t, 4>;

// Motion stores two signed 16-bit values in UNORM byte pairs.
// maxAbsNdc defines the symmetric clamp range for each component.
RGBA8 encodeMotionRGBA8(float motionX, float motionY, float maxAbsNdc = 2.0f) noexcept;
bool decodeMotionRGBA8(const RGBA8& packed, float& motionX, float& motionY,
                       float maxAbsNdc = 2.0f) noexcept;

// Depth stores normalized linear view depth as big-endian 24-bit RGB.
// Alpha=255 means valid; alpha=0 means reject this pixel.
RGBA8 encodeLinearDepthRGBA8(float depth, float nearPlane, float farPlane) noexcept;
bool decodeLinearDepthRGBA8(const RGBA8& packed, float nearPlane, float farPlane,
                            float& depth) noexcept;

} // namespace falkana::renderdata
