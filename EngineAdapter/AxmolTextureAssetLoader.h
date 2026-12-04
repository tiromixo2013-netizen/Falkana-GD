#pragma once

#include "TextureFormatPolicy.h"

#include <string>
#include <string_view>

namespace ax { class Texture2D; }

namespace falkana::engine {

struct AxmolTextureCompressionStatus;

// Loads the best prebuilt GPU-compressed variant available in the asset bundle.
// It falls back only when a variant is absent or Axmol cannot load it.
class AxmolTextureAssetLoader final {
public:
    explicit AxmolTextureAssetLoader(TextureCompressionCapabilities capabilities) noexcept
        : _capabilities(capabilities) {}

    ax::Texture2D* load(std::string_view assetBase, std::string* loadedPath = nullptr) const;

private:
    TextureCompressionCapabilities _capabilities;
};

} // namespace falkana::engine
