#include "AxmolTextureAssetLoader.h"

#include "TextureAssetVariantResolver.h"

#include "axmol/base/Director.h"
#include "axmol/platform/FileUtils.h"
#include "axmol/renderer/TextureCache.h"

#include <array>

namespace falkana::engine {

ax::Texture2D* AxmolTextureAssetLoader::load(std::string_view assetBase,
                                             std::string* loadedPath) const {
    if (assetBase.empty())
        return nullptr;

    std::array<TextureFormat, 3> candidates{
        TextureFormat::ASTC_6x6_LDR,
        TextureFormat::ETC2_RGBA8,
        TextureFormat::RGBA8
    };

    if (!_capabilities.astcLdr) {
        candidates = {TextureFormat::ETC2_RGBA8, TextureFormat::RGBA8, TextureFormat::RGBA8};
    }
    if (!_capabilities.astcLdr && !_capabilities.etc2) {
        candidates = {TextureFormat::RGBA8, TextureFormat::RGBA8, TextureFormat::RGBA8};
    }

    auto* fileUtils = ax::FileUtils::getInstance();
    auto* director = ax::Director::getInstance();
    if (!fileUtils || !director)
        return nullptr;

    auto* textureCache = director->getTextureCache();
    if (!textureCache)
        return nullptr;

    for (const auto format : candidates) {
        if (format == TextureFormat::ETC2_RGBA8 && !_capabilities.etc2)
            continue;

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

} // namespace falkana::engine
