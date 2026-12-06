#include "Gd22081ShaderTranslationBackend.h"

#include <cassert>
#include <type_traits>

using namespace falkana::gd22081;

static_assert(!std::is_abstract_v<IGlesToVulkanGlslTranslator> == false);
static_assert(!std::is_abstract_v<IVulkanGlslToSpirvCompiler> == false);

int main() {
    GdShaderCompileInput vertex{GdShaderStage::Vertex, "attribute vec4 a; void main(){gl_Position=a;}"};
    GdShaderCompileInput fragment{GdShaderStage::Fragment, "void main(){gl_FragColor=vec4(1.0);}"};
    assert(vertex.stage == GdShaderStage::Vertex);
    assert(fragment.stage == GdShaderStage::Fragment);
    assert(vertex.source.find("attribute") != std::string_view::npos);
    assert(fragment.source.find("gl_FragColor") != std::string_view::npos);

    GdShaderTranslation rejected{};
    assert(!rejected.success);
    assert(rejected.vulkanGlsl.empty());

    GdSpirvModule absent{};
    assert(!absent.success);
    assert(absent.words.empty());
}
