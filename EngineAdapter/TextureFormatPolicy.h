#pragma once
#include <cstdint>
namespace falkana::engine {
enum class TextureFormat : std::uint8_t { ASTC_6x6_LDR, RGBA8 };
struct TextureCompressionCapabilities { bool astcLdr{false}; };
struct TextureFormatDecision { TextureFormat format{TextureFormat::RGBA8}; bool compressed{false}; };
class TextureFormatPolicy final {
public:
    // ASTC LDR 6x6 is Falkana's only compressed asset format.
    static constexpr TextureFormatDecision choose(const TextureCompressionCapabilities& caps) noexcept {
        if (caps.astcLdr) return {TextureFormat::ASTC_6x6_LDR, true};
        return {TextureFormat::RGBA8, false};
    }
};
} // namespace falkana::engine
