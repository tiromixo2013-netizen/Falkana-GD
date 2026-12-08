#pragma once

#include "TextureFormatPolicy.h"

#include <string>
#include <string_view>

namespace ax { class Texture2D; }

namespace falkana::engine {

// Loads the best prebuilt GPU-compressed variant available in the asset bundle.
// It falls back only when a variant is absent or Axmol cannot load it.
class AxmolTextureAssetLoader final {
public:
    explicit AxmolTextureAssetLoader(TextureCompressionCapabilities capabilities) noexcept
        : _capabilities(capabilities) {}

    ax::Texture2D* load(std::string_view assetBase, std::string* loadedPath = nullptr) const;
#if defined(FALKANA_ENABLE_KTX2_BASIS) && FALKANA_ENABLE_KTX2_BASIS
    // Called on the render thread after Ktx2BasisTranscoder finishes on a worker.
    // Only 2D, single-layer KTX2 images are uploaded by this Axmol adapter.
    ax::Texture2D* createKtx2Texture(const struct Ktx2TranscodedImage& image) const;
#endif

private:
    TextureCompressionCapabilities _capabilities;
};

} // namespace falkana::engine
