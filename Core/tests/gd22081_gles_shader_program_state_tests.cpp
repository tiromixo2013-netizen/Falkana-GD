#include "Gd22081GlesShaderProgramState.h"

#include <cassert>
#include <memory>
#include <stdexcept>
#include <string>

using namespace falkana::gd22081;

int main() {
    Gd22081GlesShaderProgramState state(
        [](GlesShaderStage, std::string_view source) {
            return GlesCompileResult{source.find("bad") == std::string_view::npos,
                                     source.find("bad") == std::string_view::npos ? "" : "synthetic compile failure"};
        },
        [](std::string_view vertex, std::string_view fragment,
           const std::shared_ptr<void>&, const std::shared_ptr<void>&,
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
    assert(state.shaderSourceText(vs) == "attribute vec4 a_position; void main(){}");
    GlesShaderStage reportedStage = GlesShaderStage::Compute;
    assert(state.shaderStage(vs, reportedStage) && reportedStage == GlesShaderStage::Vertex);
    const char* fsrc[] = {"void main(){}"};
    assert(state.shaderSource(fs, 1, fsrc));
    assert(state.compileShader(vs) && state.shaderCompileStatus(vs));
    assert(state.compileShader(fs) && state.shaderCompileStatus(fs));

    // Compiled payloads survive beyond the callback and are invalidated by new source.
    Gd22081GlesShaderProgramState artifactState(
        [](GlesShaderStage, std::string_view) {
            return GlesCompileResult{true, {}, std::static_pointer_cast<void>(std::make_shared<int>(42))};
        });
    const auto artifactShader = artifactState.createShader(GlesShaderStage::Vertex);
    const char* artifactSource[] = {"void main(){}"};
    assert(artifactState.shaderSource(artifactShader, 1, artifactSource));
    assert(artifactState.compileShader(artifactShader));
    auto artifact = std::static_pointer_cast<int>(artifactState.shaderCompiledArtifact(artifactShader));
    assert(artifact && *artifact == 42);
    assert(artifactState.shaderSource(artifactShader, 1, artifactSource));
    assert(!artifactState.shaderCompiledArtifact(artifactShader));
    assert(*artifact == 42); // outstanding linker snapshots remain valid

    // The linker receives immutable snapshots of both compiled stage payloads.
    bool linkerSawArtifacts = false;
    Gd22081GlesShaderProgramState artifactLinkState(
        [](GlesShaderStage stage, std::string_view) {
            const int value = stage == GlesShaderStage::Vertex ? 11 : 22;
            return GlesCompileResult{true, {}, std::static_pointer_cast<void>(std::make_shared<int>(value))};
        },
        [&linkerSawArtifacts](std::string_view, std::string_view,
                              const std::shared_ptr<void>& vertexArtifact,
                              const std::shared_ptr<void>& fragmentArtifact,
                              const std::map<std::string, std::uint32_t>&) {
            const auto vertexValue = std::static_pointer_cast<int>(vertexArtifact);
            const auto fragmentValue = std::static_pointer_cast<int>(fragmentArtifact);
            linkerSawArtifacts = vertexValue && fragmentValue &&
                                 *vertexValue == 11 && *fragmentValue == 22;
            return GlesCompileResult{linkerSawArtifacts, {}};
        });
    const auto als = artifactLinkState.createShader(GlesShaderStage::Vertex);
    const auto ars = artifactLinkState.createShader(GlesShaderStage::Fragment);
    assert(artifactLinkState.shaderSource(als, 1, artifactSource));
    assert(artifactLinkState.shaderSource(ars, 1, artifactSource));
    assert(artifactLinkState.compileShader(als) && artifactLinkState.compileShader(ars));
    const auto alp = artifactLinkState.createProgram();
    assert(artifactLinkState.attachShader(alp, als) && artifactLinkState.attachShader(alp, ars));
    assert(artifactLinkState.linkProgram(alp) && artifactLinkState.programLinkStatus(alp));
    assert(linkerSawArtifacts);
    auto linkedArtifact = std::static_pointer_cast<int>(artifactLinkState.linkedProgramArtifact(alp));
    assert(linkedArtifact && *linkedArtifact == 42);
    assert(artifactLinkState.linkedProgramArtifact(alp) == linkedArtifact);

    // The compiler callback may query or mutate the state without deadlocking.
    Gd22081GlesShaderProgramState* reentrantPtr = nullptr;
    Gd22081GlesShaderProgramState reentrant(
        [&reentrantPtr](GlesShaderStage, std::string_view) {
            assert(reentrantPtr != nullptr);
            (void)reentrantPtr->currentProgram();
            return GlesCompileResult{true, {}};
        });
    reentrantPtr = &reentrant;
    const auto reentrantShader = reentrant.createShader(GlesShaderStage::Vertex);
    const char* reentrantSource[] = {"void main(){}"};
    assert(reentrant.shaderSource(reentrantShader, 1, reentrantSource));
    assert(reentrant.compileShader(reentrantShader));
    assert(reentrant.shaderCompileStatus(reentrantShader));

    Gd22081GlesShaderProgramState throwingCompiler(
        [](GlesShaderStage, std::string_view) -> GlesCompileResult {
            throw std::runtime_error("synthetic compiler exception");
        });
    const auto throwingShader = throwingCompiler.createShader(GlesShaderStage::Vertex);
    assert(throwingCompiler.shaderSource(throwingShader, 1, reentrantSource));
    assert(throwingCompiler.compileShader(throwingShader));
    assert(!throwingCompiler.shaderCompileStatus(throwingShader));
    assert(throwingCompiler.shaderInfoLog(throwingShader).find("synthetic compiler exception") != std::string::npos);

    const auto program = state.createProgram();
    assert(program == vs); // GLES shader/program names are independent namespaces
    assert(state.attachShader(program, vs));
    assert(!state.attachShader(program, vs)); // duplicate attachment is invalid
    assert(state.attachShader(program, fs));
    const auto attached = state.attachedShaders(program);
    assert(attached.size() == 2);
    assert(state.bindAttributeLocation(program, 0, "a_position"));
    assert(state.linkProgram(program) && state.programLinkStatus(program));

    // The linker callback is also invoked outside the object-state lock.
    Gd22081GlesShaderProgramState* linkerStatePtr = nullptr;
    Gd22081GlesShaderProgramState reentrantLinker(
        [](GlesShaderStage, std::string_view) { return GlesCompileResult{true, {}}; },
        [&linkerStatePtr](std::string_view vertex, std::string_view fragment,
                          const std::shared_ptr<void>&, const std::shared_ptr<void>&,
                          const std::map<std::string, std::uint32_t>&) {
            assert(linkerStatePtr != nullptr);
            (void)linkerStatePtr->programInfoLog(1);
            return GlesCompileResult{!vertex.empty() && !fragment.empty(), {}};
        });
    linkerStatePtr = &reentrantLinker;
    const auto rvs = reentrantLinker.createShader(GlesShaderStage::Vertex);
    const auto rfs = reentrantLinker.createShader(GlesShaderStage::Fragment);
    assert(reentrantLinker.shaderSource(rvs, 1, reentrantSource));
    assert(reentrantLinker.shaderSource(rfs, 1, reentrantSource));
    assert(reentrantLinker.compileShader(rvs) && reentrantLinker.compileShader(rfs));
    const auto rp = reentrantLinker.createProgram();
    assert(reentrantLinker.attachShader(rp, rvs) && reentrantLinker.attachShader(rp, rfs));
    assert(reentrantLinker.linkProgram(rp) && reentrantLinker.programLinkStatus(rp));

    // GLES permits changing attachments after a successful link; the current
    // executable remains linked until the application explicitly relinks.
    const auto extra = state.createShader(GlesShaderStage::Vertex);
    const char* extraSource[] = {"void main(){ gl_Position = vec4(0.0); }"};
    assert(state.shaderSource(extra, 1, extraSource));
    assert(state.compileShader(extra) && state.shaderCompileStatus(extra));
    assert(state.attachShader(program, extra));
    assert(state.programLinkStatus(program));
    assert(state.detachShader(program, extra));
    assert(state.programLinkStatus(program));
    assert(state.deleteShader(extra));

    assert(state.setActiveUniforms(program, {"u_color"}));
    assert(state.getUniformLocation(program, "u_missing") == -1);
    assert(state.getUniformLocation(program, "u_color") == 0);
    assert(state.getUniformLocation(program, "u_color") == 0);
    assert(state.useProgram(program) && state.currentProgram() == program);
    assert(state.bindAttributeLocation(program, 1, "a_other"));
    assert(state.linkProgram(program) && state.programLinkStatus(program)); // binding applies on next link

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
    assert(state.shaderDeleteStatus(vs));
    assert(state.deleteProgram(program)); // current program deletion is deferred
    assert(state.programDeleteStatus(program));
    assert(state.currentProgram() == program);
    assert(state.useProgram(0)); // actual destruction occurs after unbinding
    assert(state.currentProgram() == 0);
    assert(!state.programDeleteStatus(program));
    assert(state.deleteShader(fs));
    assert(state.deleteProgram(badProgram));

    // A compiler without a linker must never report a linked GLES program.
    Gd22081GlesShaderProgramState noLinker(
        [](GlesShaderStage, std::string_view) { return GlesCompileResult{true, {}}; });
    const auto nvs = noLinker.createShader(GlesShaderStage::Vertex);
    const auto nfs = noLinker.createShader(GlesShaderStage::Fragment);
    const char* source[] = {"void main(){}"};
    assert(noLinker.shaderSource(nvs, 1, source) && noLinker.compileShader(nvs));
    assert(noLinker.shaderSource(nfs, 1, source) && noLinker.compileShader(nfs));
    const auto np = noLinker.createProgram();
    assert(noLinker.attachShader(np, nvs) && noLinker.attachShader(np, nfs));
    assert(noLinker.linkProgram(np) && !noLinker.programLinkStatus(np));
    assert(noLinker.programInfoLog(np).find("No GLES program linker") != std::string::npos);
    return 0;
}
