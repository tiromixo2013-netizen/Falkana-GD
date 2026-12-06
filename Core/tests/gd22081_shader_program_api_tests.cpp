#include "Gd22081ShaderProgramApi.h"

#include <cassert>
#include <string>
#include <vector>

using namespace falkana::gd22081;

class MockCompiler final : public IGd22081ShaderCompileBackend {
public:
    GdShaderCompileResult compile(
        ShaderStage, const std::vector<std::string>& fragments) override {
        if (fragments.empty())
            return {false, {}, "no source"};
        for (const auto& fragment : fragments) {
            if (fragment.find("compile_fail") != std::string::npos)
                return {false, {}, "mock compile failure"};
        }
        return {true, {0x07230203u, 1u, 2u, 3u, 4u}, "mock compile ok"};
    }
};

class MockLinker final : public IGd22081ProgramLinkBackend {
public:
    GdProgramLinkResult link(
        const std::vector<GdCompiledShaderView>& shaders) override {
        bool vertex = false;
        bool fragment = false;
        for (const auto& shader : shaders) {
            if (shader.spirv == nullptr || shader.spirv->empty())
                return {false, "missing compiled module", {}, {}};
            vertex = vertex || shader.stage == ShaderStage::Vertex;
            fragment = fragment || shader.stage == ShaderStage::Fragment;
        }
        if (!vertex || !fragment)
            return {false, "both stages required", {}, {}};
        return {true, "mock link ok", {{"u_color", 5}}, {{"a_position", 0}}};
    }
};

int main() {
    Gd22081ShaderProgramStore store;
    Gd22081ShaderSourceCapture capture;
    MockCompiler compiler;
    MockLinker linker;
    Gd22081ShaderProgramApi api(store, capture, compiler, linker);

    assert(api.createShader(1, ShaderStage::Vertex));
    assert(api.createShader(2, ShaderStage::Fragment));
    assert(api.createProgram(9));

    const char* vertexParts[] = {
        "attribute vec4 a_",
        "position; void main(){gl_Position=a_position;}"
    };
    const char* fragmentParts[] = {
        "precision mediump float;",
        "void main(){gl_FragColor=vec4(1.0);}"
    };
    assert(api.shaderSource(1, 2, vertexParts));
    assert(api.shaderSource(2, 2, fragmentParts));
    assert(api.shaderSourceText(1) ==
        "attribute vec4 a_position; void main(){gl_Position=a_position;}");

    assert(api.compileShader(1));
    assert(api.compileShader(2));
    assert(api.shaderCompileStatus(1));
    assert(api.shaderCompileStatus(2));
    assert(api.shaderInfoLog(1) == "mock compile ok");

    assert(api.attachShader(9, 1));
    assert(api.attachShader(9, 2));
    assert(api.linkProgram(9));
    assert(api.programLinkStatus(9));
    assert(api.programInfoLog(9) == "mock link ok");
    assert(api.uniformLocation(9, "u_color") == 5);
    assert(api.attributeLocation(9, "a_position") == 0);
    assert(api.uniformLocation(9, "not_active") == -1);

    // Invalid source capture leaves the prior source and compiled state intact.
    std::vector<const char*> tooMany(65, "x");
    assert(!api.shaderSource(1, 65, tooMany.data()));
    assert(api.shaderCompileStatus(1));
    assert(api.shaderSourceText(1).find("a_position") != std::string::npos);

    // A valid source replacement invalidates compilation and link metadata.
    const char* replacement[] = {"attribute vec4 a_position; void main(){gl_Position=a_position;}"};
    assert(api.shaderSource(1, 1, replacement));
    assert(!api.shaderCompileStatus(1));
    assert(!api.programLinkStatus(9));
    assert(api.uniformLocation(9, "u_color") == -1);
    assert(api.compileShader(1));
    assert(api.linkProgram(9));

    // Compiler and linker failures remain visible and never report a linked program.
    const char* badFragment[] = {"compile_fail"};
    assert(api.shaderSource(2, 1, badFragment));
    assert(!api.compileShader(2));
    assert(!api.shaderCompileStatus(2));
    assert(api.shaderInfoLog(2) == "mock compile failure");
    assert(!api.programLinkStatus(9));
    assert(!api.linkProgram(9));
    assert(api.programInfoLog(9) == "An attached shader has no successful compiled module");

    const char* goodFragment[] = {
        "precision mediump float; void main(){gl_FragColor=vec4(1.0);}"
    };
    assert(api.shaderSource(2, 1, goodFragment));
    assert(api.compileShader(2));
    assert(api.linkProgram(9));

    // Delete the current program: it remains alive until it is unbound.
    assert(api.useProgram(9));
    assert(api.deleteProgram(9));
    assert(api.programDeleteStatus(9));
    assert(store.program(9) != nullptr);
    assert(api.useProgram(0));
    assert(store.program(9) == nullptr);
    assert(api.programInfoLog(9).empty());

    // Program destruction detaches shaders; explicit shader deletion then collects.
    assert(api.deleteShader(1));
    assert(store.shader(1) == nullptr);
    assert(api.deleteShader(2));
    assert(store.shader(2) == nullptr);
}
