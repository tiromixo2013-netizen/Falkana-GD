#include "AxmolTextureAssetLoader.h"
#include "TextureAssetVariantResolver.h"
#include "axmol/base/Director.h"
#include "axmol/platform/FileUtils.h"
#include "axmol/renderer/TextureCache.h"
#include <array>

namespace falkana::engine {
ax::Texture2D* AxmolTextureAssetLoader::load(std::string_view assetBase, std::string* loadedPath) const {
    if (assetBase.empty()) return nullptr;
    const std::array<TextureFormat, 2> candidates{TextureFormat::ASTC_6x6_LDR, TextureFormat::RGBA8};
    const std::array<bool, 2> enabled{_capabilities.astcLdr, true};
    auto* fileUtils = ax::FileUtils::getInstance();
    auto* director = ax::Director::getInstance();
    if (!fileUtils || !director) return nullptr;
    auto* textureCache = director->getTextureCache();
    if (!textureCache) return nullptr;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (!enabled[i]) continue;
        const auto path = TextureAssetVariantResolver::resolve(assetBase, candidates[i]);
        if (!fileUtils->isFileExist(path)) continue;
        if (auto* texture = textureCache->addImage(path)) {
            if (loadedPath) *loadedPath = path;
            return texture;
        }
    }
    return nullptr;
}
} // namespace falkana::engine
