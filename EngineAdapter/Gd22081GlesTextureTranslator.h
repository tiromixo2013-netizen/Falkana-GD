#pragma once

#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsCommandBridge.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace falkana::gd22081 {

// GLES 2 TEXTURE_2D translation. Supported unsigned-byte formats are converted
// to RGBA8; unsupported formats fail with the GLES error rather than being reinterpreted.
class Gd22081GlesTextureTranslator final {
public:
    using Name = std::uint32_t;

    static constexpr std::uint32_t Texture2D = 0x0DE1;
    static constexpr std::uint32_t Texture0 = 0x84C0;
    static constexpr std::uint32_t MinimumTextureUnits = 8;
    static constexpr std::uint32_t MaximumTextureUnits = 32;
    static constexpr std::uint32_t Alpha = 0x1906;
    static constexpr std::uint32_t Luminance = 0x1909;
    static constexpr std::uint32_t LuminanceAlpha = 0x190A;
    static constexpr std::uint32_t RGB = 0x1907;
    static constexpr std::uint32_t RGBA = 0x1908;
    static constexpr std::uint32_t UnpackAlignment = 0x0CF5;
    static constexpr std::uint32_t UnsignedByte = 0x1401;
    static constexpr std::uint32_t TextureMinFilter = 0x2801;
    static constexpr std::uint32_t TextureMagFilter = 0x2800;
    static constexpr std::uint32_t TextureWrapS = 0x2802;
    static constexpr std::uint32_t TextureWrapT = 0x2803;
    static constexpr std::int32_t Nearest = 0x2600;
    static constexpr std::int32_t Linear = 0x2601;
    static constexpr std::int32_t NearestMipmapNearest = 0x2700;
    static constexpr std::int32_t LinearMipmapNearest = 0x2701;
    static constexpr std::int32_t NearestMipmapLinear = 0x2702;
    static constexpr std::int32_t LinearMipmapLinear = 0x2703;
    static constexpr std::int32_t Repeat = 0x2901;
    static constexpr std::int32_t ClampToEdge = 0x812F;
    static constexpr std::int32_t MirroredRepeat = 0x8370;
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
    static constexpr std::uint64_t FalkanaEtc1 = 0xF004u;
    static constexpr std::uint64_t FalkanaEtc2Rgb = 0xF005u;
    static constexpr std::uint64_t FalkanaEtc2Rgba = 0xF006u;
    static constexpr std::uint64_t FalkanaAstc6x6 = 0xF007u;

    Gd22081GlesTextureTranslator(GraphicsCommandBridge& bridge,
                                 GlObjectNameRegistry& names,
                                 std::uint32_t maxTextureUnits = MinimumTextureUnits)
        : bridge_(bridge), names_(names),
          maxTextureUnits_(maxTextureUnits < MinimumTextureUnits
              ? MinimumTextureUnits : (maxTextureUnits > MaximumTextureUnits
                  ? MaximumTextureUnits : maxTextureUnits)) {}

    void genTextures(std::int32_t count, Name* output);
    void deleteTextures(std::int32_t count, const Name* textures);
    void activeTexture(std::uint32_t texture);
    void bindTexture(std::uint32_t target, Name texture);
    void texParameteri(std::uint32_t target, std::uint32_t pname, std::int32_t param);
    void pixelStorei(std::uint32_t pname, std::int32_t param);
    void generateMipmap(std::uint32_t target);
    std::int32_t unpackAlignment() const noexcept;
    void compressedTexImage2D(std::uint32_t target, std::int32_t level,
                              std::uint32_t internalFormat, std::int32_t width,
                              std::int32_t height, std::int32_t border,
                              std::int32_t imageSize, const void* data);
    void texImage2D(std::uint32_t target, std::int32_t level,
                    std::int32_t internalFormat, std::int32_t width,
                    std::int32_t height, std::int32_t border,
                    std::uint32_t format, std::uint32_t type,
                    const void* pixels);
    std::uint32_t getError() noexcept;
    Name boundTexture2D() const noexcept;
    bool textureStorage(Name name, std::uint32_t& width, std::uint32_t& height) const noexcept;
    bool textureColorRenderable(Name name) const noexcept;
    Name boundTexture2D(std::uint32_t unit) const noexcept;
    std::uint32_t activeTextureUnit() const noexcept;
    std::uint32_t maxTextureUnits() const noexcept { return maxTextureUnits_; }

private:
    struct TextureState {
        std::uint32_t width{0};
        std::uint32_t height{0};
        std::uint32_t levels{0};
        std::uint32_t allocatedMipLevels{0};
        std::vector<std::vector<std::uint8_t>> mipPixels;
        bool allocated{false};
        bool compressed{false};
        std::uint64_t pixelFormat{FalkanaRgba8};
        std::uint64_t minFilter{0};
        std::uint64_t magFilter{1};
        std::uint64_t mipFilter{1};
        std::uint64_t wrapS{0};
        std::uint64_t wrapT{0};
    };

    void setError(std::uint32_t error) noexcept;

    GraphicsCommandBridge& bridge_;
    GlObjectNameRegistry& names_;
    mutable std::mutex mutex_;
    std::unordered_map<Name, TextureState> textures_;
    const std::uint32_t maxTextureUnits_;
    std::array<Name, MaximumTextureUnits> texture2DBindings_{};
    std::uint32_t activeTextureUnit_{0};
    std::uint32_t unpackAlignment_{4};
    std::uint32_t error_{NoError};
};

} // namespace falkana::gd22081
