#pragma once

#include "TextureFormatPolicy.h"
#include <string>
#include <string_view>

namespace falkana::engine {
class TextureAssetVariantResolver final {
public:
    static std::string resolve(std::string_view assetBase, TextureFormat format) {
        if (assetBase.empty()) return {};
        std::string path(assetBase);
        switch (format) {
        case TextureFormat::ASTC_6x6_LDR: path += ".astc.pvr"; break;
        case TextureFormat::RGBA8: path += ".png"; break;
        }
        return path;
    }
};
} // namespace falkana::engine
