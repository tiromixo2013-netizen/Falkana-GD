#include "Gd22081ShaderTranslationBackend.h"

#include <cassert>
#include <type_traits>

using namespace falkana::gd22081;

static_assert(std::is_base_of_v<IGlesToVulkanSpirvTranslator, AngleGlesToSpirvTranslator>);

int main() {
    GdShaderCompileInput vertex{
        GdShaderStage::Vertex,
        {"attribute vec4 a; void main(){gl_Position=a;}"}
    };
    GdShaderCompileInput fragment{
        GdShaderStage::Fragment,
        {"precision mediump float; void main(){gl_FragColor=vec4(1.0);}"}
    };
    assert(vertex.stage == GdShaderStage::Vertex);
    assert(fragment.stage == GdShaderStage::Fragment);
    assert(vertex.sourceFragments.size() == 1);
    assert(fragment.sourceFragments.size() == 1);

    GdSpirvModule rejected{};
    assert(!rejected.success);
    assert(rejected.words.empty());

    AngleGlesToSpirvTranslator translator;
    const auto empty = translator.translate({GdShaderStage::Vertex, {}});
    assert(!empty.success);
    assert(empty.words.empty());
    assert(!empty.diagnostics.empty());
}
