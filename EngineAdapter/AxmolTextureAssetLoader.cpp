#include "AxmolTextureAssetLoader.h"

#include "TextureAssetVariantResolver.h"
#if defined(FALKANA_ENABLE_KTX2_BASIS) && FALKANA_ENABLE_KTX2_BASIS
#    include "Ktx2BasisTranscoder.h"
#    include "axmol/renderer/Texture2D.h"
#    include <limits>
#    include <vector>
#endif

#include "axmol/base/Director.h"
#include "axmol/platform/FileUtils.h"
#include "axmol/renderer/TextureCache.h"

#include <array>

namespace falkana::engine {

ax::Texture2D* AxmolTextureAssetLoader::load(std::string_view assetBase,
                                             std::string* loadedPath) const {
    if (assetBase.empty())
        return nullptr;

    const std::array<TextureFormat, 3> candidates{
        TextureFormat::ASTC_6x6_LDR,
        TextureFormat::ETC2_RGBA8,
        TextureFormat::RGBA8
    };
    const std::array<bool, 3> enabled{
        _capabilities.astcLdr,
        _capabilities.etc2,
        true
    };

    auto* fileUtils = ax::FileUtils::getInstance();
    auto* director = ax::Director::getInstance();
    if (!fileUtils || !director)
        return nullptr;

    auto* textureCache = director->getTextureCache();
    if (!textureCache)
        return nullptr;

    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (!enabled[i])
            continue;
        const auto format = candidates[i];

        const auto path = TextureAssetVariantResolver::resolve(assetBase, format);
        if (!fileUtils->isFileExist(path))
            continue;

        if (auto* texture = textureCache->addImage(path)) {
            if (loadedPath)
                *loadedPath = path;
            return texture;
        }
    }

    return nullptr;
}


#if defined(FALKANA_ENABLE_KTX2_BASIS) && FALKANA_ENABLE_KTX2_BASIS
ax::Texture2D* AxmolTextureAssetLoader::createKtx2Texture(
    const Ktx2TranscodedImage& image) const {
    if (image.width == 0 || image.height == 0 || image.levels == 0 ||
        image.width > std::numeric_limits<std::uint16_t>::max() ||
        image.height > std::numeric_limits<std::uint16_t>::max() ||
        image.layers != 1 || image.faces != 1 ||
        image.subresources.size() != image.levels)
        return nullptr;

    ax::rhi::PixelFormat pixelFormat = ax::rhi::PixelFormat::RGBA8;
    switch (image.targetFormat) {
    case TextureFormat::ASTC_6x6_LDR:
        if (image.srgb && !_capabilities.astcLdrSrgb)
            return nullptr;
        if (!_capabilities.astcLdr)
            return nullptr;
        pixelFormat = ax::rhi::PixelFormat::ASTC6x6;
        break;
    case TextureFormat::ETC2_RGBA8:
        if (image.srgb && !_capabilities.etc2Srgb)
            return nullptr;
        if (!_capabilities.etc2)
            return nullptr;
        pixelFormat = ax::rhi::PixelFormat::ETC2_RGBA;
        break;
    case TextureFormat::RGBA8:
        pixelFormat = ax::rhi::PixelFormat::RGBA8;
        break;
    }

    std::vector<ax::TextureSliceData> slices;
    slices.reserve(image.subresources.size());
    for (const auto& subresource : image.subresources) {
        if (subresource.level >= image.levels ||
            subresource.bytes.empty() ||
            subresource.bytes.size() > std::numeric_limits<std::uint32_t>::max())
            return nullptr;
        slices.push_back(ax::TextureSliceData{
            subresource.bytes.data(),
            static_cast<std::uint32_t>(subresource.bytes.size()),
            0,
            static_cast<std::uint16_t>(subresource.level)
        });
    }

    ax::rhi::TextureDesc desc{};
    desc.width = static_cast<std::uint16_t>(image.width);
    desc.height = static_cast<std::uint16_t>(image.height);
    desc.depth = 1;
    desc.arraySize = 1;
    desc.mipLevels = static_cast<std::uint16_t>(image.levels);
    desc.textureType = ax::rhi::TextureType::TEXTURE_2D;
    desc.pixelFormat = pixelFormat;
    desc.textureUsage = ax::rhi::TextureUsage::READ;
    desc.colorSpace = image.srgb ? ax::rhi::ColorSpace::Srgb : ax::rhi::ColorSpace::Linear;

    auto* texture = new ax::Texture2D();
    if (!texture->initWithSpec(desc, slices)) {
        texture->release();
        return nullptr;
    }
    return texture->autorelease();
}
#endif

} // namespace falkana::engine
