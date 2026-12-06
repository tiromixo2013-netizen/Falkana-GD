#include "Gd22081ShaderTranslationBackend.h"

#include <spirv-tools/libspirv.hpp>

#include <iostream>
#include <string_view>

using namespace falkana::gd22081;

int main() {
    AngleGlesToSpirvTranslator translator;
    constexpr std::string_view vertex =
        "attribute vec4 a_position; void main(){ gl_Position=a_position; }";
    constexpr std::string_view fragment =
        "precision mediump float; void main(){ gl_FragColor=vec4(1.0); }";

    const auto vs = translator.translate({GdShaderStage::Vertex, vertex});
    const auto fs = translator.translate({GdShaderStage::Fragment, fragment});
    if (!vs.success) {
        std::cerr << "Vertex translation failed: " << vs.diagnostics << std::endl;
        return 1;
    }
    if (!fs.success) {
        std::cerr << "Fragment translation failed: " << fs.diagnostics << std::endl;
        return 2;
    }

    spvtools::SpirvTools validator(SPV_ENV_VULKAN_1_1);
    if (!validator.Validate(vs.words.data(), vs.words.size())) {
        std::cerr << "Vertex SPIR-V validation failed" << std::endl;
        return 3;
    }
    if (!validator.Validate(fs.words.data(), fs.words.size())) {
        std::cerr << "Fragment SPIR-V validation failed" << std::endl;
        return 4;
    }
    return 0;
}
