#pragma once

#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsCommandBridge.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace falkana::gd22081 {

// GLES 2 TEXTURE_2D translation. This first slice intentionally supports the
// portable RGBA/UNSIGNED_BYTE storage path only; unsupported formats fail
// with the GLES error rather than being silently reinterpreted.
class Gd22081GlesTextureTranslator final {
public:
    using Name = std::uint32_t;

    static constexpr std::uint32_t Texture2D = 0x0DE1;
    static constexpr std::uint32_t RGBA = 0x1908;
    static constexpr std::uint32_t UnsignedByte = 0x1401;
    static constexpr std::uint32_t NoError = 0;
    static constexpr std::uint32_t InvalidEnum = 0x0500;
    static constexpr std::uint32_t InvalidValue = 0x0501;
    static constexpr std::uint32_t InvalidOperation = 0x0502;
    static constexpr std::uint32_t OutOfMemory = 0x0505;
    static constexpr std::size_t MaxTextureBytes = 64u * 1024u * 1024u;

    // Private bridge tokens decoded by the Vulkan executor; never GLES enums.
    static constexpr std::uint64_t FalkanaRgba8 = 0xF001u;
    static constexpr std::uint64_t FalkanaReadOnly = 0xF002u;
    static constexpr std::uint64_t FalkanaTexture2D = 0xF003u;

    Gd22081GlesTextureTranslator(GraphicsCommandBridge& bridge,
                                 GlObjectNameRegistry& names)
        : bridge_(bridge), names_(names) {}

    void genTextures(std::int32_t count, Name* output);
    void deleteTextures(std::int32_t count, const Name* textures);
    void bindTexture(std::uint32_t target, Name texture);
    void texImage2D(std::uint32_t target, std::int32_t level,
                    std::int32_t internalFormat, std::int32_t width,
                    std::int32_t height, std::int32_t border,
                    std::uint32_t format, std::uint32_t type,
                    const void* pixels);
    std::uint32_t getError() noexcept;
    Name boundTexture2D() const noexcept;

private:
    struct TextureState {
        std::uint32_t width{0};
        std::uint32_t height{0};
        std::uint32_t levels{0};
        bool allocated{false};
    };

    void setError(std::uint32_t error) noexcept;

    GraphicsCommandBridge& bridge_;
    GlObjectNameRegistry& names_;
    mutable std::mutex mutex_;
    std::unordered_map<Name, TextureState> textures_;
    Name texture2D_{0};
    std::uint32_t error_{NoError};
};

} // namespace falkana::gd22081
