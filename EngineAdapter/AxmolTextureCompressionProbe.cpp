#include "AxmolTextureCompressionProbe.h"

#include "axmol/base/Environment.h"

namespace falkana::engine {

AxmolTextureCompressionStatus AxmolTextureCompressionProbe::query() {
    auto* environment = ax::Environment::getInstance();
    environment->gatherGPUInfo();

    TextureCompressionCapabilities capabilities{
        .astcLdr = environment->supportsASTC(),
        .etc2 = environment->supportsETC2(),
    };
    return {capabilities, TextureFormatPolicy::choose(capabilities)};
}

const char* AxmolTextureCompressionProbe::formatName(TextureFormat format) noexcept {
    switch (format) {
    case TextureFormat::ASTC_4x4_LDR: return "ASTC 6x6 LDR";
    case TextureFormat::ETC2_RGBA8: return "ETC2 RGBA8";
    case TextureFormat::RGBA8: return "RGBA8 fallback";
    }
    return "Unknown";
}

} // namespace falkana::engine
