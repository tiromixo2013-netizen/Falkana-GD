#pragma once

#include "Gd22081GlVertexInputState.h"
#include "axmol/rhi/Program.h"
#include "axmol/rhi/VertexLayout.h"

#include <cstdint>
#include <string>

namespace falkana::engine {

// Resolves GLES vertex-array state against the linked Axmol Program reflection.
// Axmol's pinned VertexLayoutDesc has one per-vertex binding/stride, so this
// adapter deliberately accepts only a single shared VBO and common effective
// stride. Unsupported GLES formats and missing active attributes fail closed.
class Gd22081AxmolVertexLayoutResolver final {
public:
    static bool resolve(const ax::rhi::Program& program,
                        const Gd22081GlVertexInputState& state,
                        ax::rhi::VertexLayoutDesc& outLayout,
                        std::uint32_t& outVertexBuffer,
                        std::string* outError = nullptr);
};

} // namespace falkana::engine
