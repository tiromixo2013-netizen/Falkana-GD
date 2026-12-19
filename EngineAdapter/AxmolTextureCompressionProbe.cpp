#include "AxmolTextureCompressionProbe.h"
#include "axmol/base/Environment.h"

namespace falkana::engine {
AxmolTextureCompressionStatus AxmolTextureCompressionProbe::query() {
    auto* environment = ax::Environment::getInstance();
    environment->gatherGPUInfo();
    TextureCompressionCapabilities capabilities{.astcLdr = environment->supportsASTC()};
    return {capabilities, TextureFormatPolicy::choose(capabilities)};
}
const char* AxmolTextureCompressionProbe::formatName(TextureFormat format) noexcept {
    switch (format) {
    case TextureFormat::ASTC_6x6_LDR: return "ASTC 6x6 LDR";
    case TextureFormat::RGBA8: return "RGBA8 fallback";
    }
    return "Unknown";
}
} // namespace falkana::engine
