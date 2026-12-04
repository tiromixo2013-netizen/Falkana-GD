#pragma once

#include <cstdint>

namespace falkana::engine {

enum class TextureFormat : std::uint8_t {
    ASTC_LDR_6x6,
    ETC2_RGBA8,
    RGBA8
};

// Values must come from the active Axmol RHI/device capability probe.
// Vulkan ASTC/ETC2 are feature flags, not assumptions based on API version.
struct TextureCompressionCapabilities {
    bool astcLdr{false};
    bool etc2{false};
};

struct TextureFormatDecision {
    TextureFormat format{TextureFormat::RGBA8};
    bool compressed{false};
};

class TextureFormatPolicy final {
public:
    // ASTC is preferred for bandwidth/memory efficiency; ETC2 is the
    // portable GLES 3.x fallback; RGBA8 is the universal uncompressed fallback.
    static constexpr TextureFormatDecision choose(
        const TextureCompressionCapabilities& caps) noexcept {
        if (caps.astcLdr) return {TextureFormat::ASTC_LDR_6x6, true};
        if (caps.etc2) return {TextureFormat::ETC2_RGBA8, true};
        return {TextureFormat::RGBA8, false};
    }
};

} // namespace falkana::engine
