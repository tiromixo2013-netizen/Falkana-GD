#pragma once

#include "TextureFormatPolicy.h"

namespace falkana::engine {

struct AxmolTextureCompressionStatus {
    TextureCompressionCapabilities capabilities;
    TextureFormatDecision selected;
};

class AxmolTextureCompressionProbe final {
public:
    // Must be called after Axmol has created its graphics device/context.
    static AxmolTextureCompressionStatus query();
    static const char* formatName(TextureFormat format) noexcept;
};

} // namespace falkana::engine
