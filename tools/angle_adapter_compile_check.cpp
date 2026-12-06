#include "Gd22081ShaderTranslationBackend.h"

#include <spirv-tools/libspirv.hpp>

#include <cassert>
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

    assert(vs.success);
    assert(fs.success);
    assert(vs.words.size() >= 5 && vs.words[0] == 0x07230203u);
    assert(fs.words.size() >= 5 && fs.words[0] == 0x07230203u);

    spvtools::SpirvTools validator(SPV_ENV_VULKAN_1_1);
    assert(validator.Validate(vs.words.data(), vs.words.size()));
    assert(validator.Validate(fs.words.data(), fs.words.size()));
}
