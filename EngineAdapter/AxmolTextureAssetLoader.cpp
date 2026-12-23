#include "AxmolTextureAssetLoader.h"
#include "TextureAssetVariantResolver.h"
#include "axmol/base/Director.h"
#include "axmol/platform/FileUtils.h"
#include "axmol/renderer/TextureCache.h"

namespace falkana::engine {

ax::Texture2D* AxmolTextureAssetLoader::load(
    std::string_view assetBase, std::string* loadedPath) const {
    if (assetBase.empty() || !_capabilities.astcLdr)
        return nullptr;

    auto* fileUtils = ax::FileUtils::getInstance();
    auto* director = ax::Director::getInstance();
    if (!fileUtils || !director)
        return nullptr;

    auto* textureCache = director->getTextureCache();
    if (!textureCache)
        return nullptr;

    // Falkana packages ASTC-only source textures. Do not silently fall back to
    // PNG/RGBA8: those files are intentionally absent from the APK.
    const auto path = TextureAssetVariantResolver::resolve(
        assetBase, TextureFormat::ASTC_6x6_LDR);
    if (!fileUtils->isFileExist(path))
        return nullptr;

    auto* texture = textureCache->addImage(path);
    if (!texture)
        return nullptr;

    if (loadedPath)
        *loadedPath = path;
    return texture;
}

} // namespace falkana::engine
