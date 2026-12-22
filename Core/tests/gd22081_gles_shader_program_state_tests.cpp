#include "Gd22081GlesShaderProgramState.h"

#include <cassert>
#include <string>

using namespace falkana::gd22081;

int main() {
    Gd22081GlesShaderProgramState state(
        [](GlesShaderStage, std::string_view source) {
            return GlesCompileResult{source.find("bad") == std::string_view::npos,
                                     source.find("bad") == std::string_view::npos ? "" : "synthetic compile failure"};
        },
        [](std::string_view vertex, std::string_view fragment,
           const std::map<std::string, std::uint32_t>& bindings) {
            const bool valid = !vertex.empty() && !fragment.empty() &&
                               bindings.count("a_position") == 1 &&
                               bindings.at("a_position") == 0;
            return GlesCompileResult{valid, valid ? "" : "synthetic link failure"};
        });

    const auto vs = state.createShader(GlesShaderStage::Vertex);
    const auto fs = state.createShader(GlesShaderStage::Fragment);
    const char* vsrc[] = {"attribute vec4 a_", "position; void main(){}"};
    const std::int32_t lengths[] = {19, -1};
    assert(state.shaderSource(vs, 2, vsrc, lengths));
    const char* fsrc[] = {"void main(){}"};
    assert(state.shaderSource(fs, 1, fsrc));
    assert(state.compileShader(vs) && state.shaderCompileStatus(vs));
    assert(state.compileShader(fs) && state.shaderCompileStatus(fs));

    const auto program = state.createProgram();
    assert(state.attachShader(program, vs));
    assert(state.attachShader(program, fs));
    assert(state.bindAttributeLocation(program, 0, "a_position"));
    assert(state.linkProgram(program) && state.programLinkStatus(program));
    assert(state.setActiveUniforms(program, {"u_color"}));
    assert(state.getUniformLocation(program, "u_missing") == -1);
    assert(state.getUniformLocation(program, "u_color") == 0);
    assert(state.getUniformLocation(program, "u_color") == 0);
    assert(state.useProgram(program) && state.currentProgram() == program);
    assert(!state.bindAttributeLocation(program, 1, "a_other"));

    const auto failed = state.createShader(GlesShaderStage::Vertex);
    const char* bad[] = {"bad shader"};
    assert(state.shaderSource(failed, 1, bad));
    assert(state.compileShader(failed) && !state.shaderCompileStatus(failed));
    const auto badProgram = state.createProgram();
    assert(state.attachShader(badProgram, failed));
    assert(state.attachShader(badProgram, fs));
    assert(state.linkProgram(badProgram) && !state.programLinkStatus(badProgram));
    assert(!state.useProgram(badProgram));

    assert(state.deleteShader(vs)); // deferred while attached
    assert(state.deleteProgram(program));
    assert(state.currentProgram() == 0);
    assert(state.deleteShader(fs));
    assert(state.deleteProgram(badProgram));
    return 0;
}
