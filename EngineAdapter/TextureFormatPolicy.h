#pragma once

#include <cstdint>

namespace falkana::engine {

enum class TextureFormat : std::uint8_t {
    ASTC_6x6_LDR,
    ETC2_RGBA8,
    RGBA8
};

struct TextureCompressionCapabilities {
    bool astcLdr{false};
    bool etc2{false};
    bool astcLdrSrgb{false};
    bool etc2Srgb{false};
};

struct TextureFormatDecision {
    TextureFormat format{TextureFormat::RGBA8};
    bool compressed{false};
};

class TextureFormatPolicy final {
public:
    // ASTC 6x6 is selected because the pinned Axmol RHI probes that exact
    // Vulkan format. ETC2 RGBA8 is the fallback; RGBA8 is universally safe.
    static constexpr TextureFormatDecision choose(
        const TextureCompressionCapabilities& caps) noexcept {
        if (caps.astcLdr) return {TextureFormat::ASTC_6x6_LDR, true};
        if (caps.etc2) return {TextureFormat::ETC2_RGBA8, true};
        return {TextureFormat::RGBA8, false};
    }
};

} // namespace falkana::engine
