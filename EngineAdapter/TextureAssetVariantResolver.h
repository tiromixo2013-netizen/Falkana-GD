#pragma once

#include "TextureFormatPolicy.h"

#include <string>
#include <string_view>

namespace falkana::engine {

// Resolves prebuilt texture variants. Compressed variants use Axmol-supported
// PVR v3 containers; PNG is the uncompressed source fallback.
class TextureAssetVariantResolver final {
public:
    static std::string resolve(std::string_view assetBase, TextureFormat format) {
        if (assetBase.empty()) return {};
        std::string path(assetBase);
        switch (format) {
        case TextureFormat::ASTC_6x6_LDR: path += ".astc.pvr"; break;
        case TextureFormat::ETC2_RGBA8: path += ".etc2.pvr"; break;
        case TextureFormat::RGBA8: path += ".png"; break;
        }
        return path;
    }
};

} // namespace falkana::engine
