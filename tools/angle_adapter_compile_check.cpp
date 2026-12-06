#include "Gd22081ShaderTranslationBackend.h"

#include <spirv-tools/libspirv.hpp>

#include <iostream>
#include <string_view>
#include <vector>

using namespace falkana::gd22081;

int main() {
    AngleGlesToSpirvTranslator translator;
    constexpr std::string_view vertex =
        "attribute vec4 a_position; void main(){ gl_Position=a_position; }";
    constexpr std::string_view fragment =
        "precision mediump float; void main(){ gl_FragColor=vec4(1.0); }";

    const auto vs = translator.translate({GdShaderStage::Vertex, {vertex}});
    const auto fs = translator.translate({GdShaderStage::Fragment, {fragment}});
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

    const auto split = translator.translate(
        {GdShaderStage::Vertex, {"attribute vec4 a_", "position; void main(){ gl_Position=a_position; }"}});
    if (!split.success || !validator.Validate(split.words.data(), split.words.size())) {
        std::cerr << "Multi-string GLES source compilation failed: " << split.diagnostics << std::endl;
        return 5;
    }

    const auto empty = translator.translate({GdShaderStage::Vertex, {}});
    if (empty.success || empty.words.size() != 0) {
        std::cerr << "Empty source must fail closed" << std::endl;
        return 6;
    }
    return 0;
}
