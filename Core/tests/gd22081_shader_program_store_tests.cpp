#include "Gd22081ShaderProgramStore.h"

#include <cassert>

using namespace falkana::gd22081;

int main() {
    Gd22081ShaderProgramStore store;
    assert(store.createShader(1, ShaderStage::Vertex));
    assert(store.createShader(2, ShaderStage::Fragment));
    assert(store.createProgram(9));
    assert(!store.attach(9, 77));
    assert(store.attach(9, 1));
    assert(store.attach(9, 2));
    assert(!store.attach(9, 1));

    // A program cannot link until all attached shader objects report success.
    assert(!store.markLinked(9, true));
    assert(store.setCompiled(1, true));
    assert(store.setCompiled(2, true));
    assert(store.markLinked(9, true));
    const auto generation = store.program(9)->linkGeneration;

    // Reflection locations are provided by the linker and scoped to one link.
    assert(store.setUniformLocation(9, "u_color", 3));
    assert(store.setAttributeLocation(9, "a_position", 0));
    assert(store.uniformLocation(9, "u_color") == 3);
    assert(store.attributeLocation(9, "a_position") == 0);
    assert(store.uniformLocation(9, "missing") == -1);

    // Shader deletion is deferred while it remains attached to a program.
    assert(store.markShaderDelete(1));
    assert(store.shader(1) != nullptr && store.shader(1)->deletePending);
    assert(store.detach(9, 1));
    assert(store.shader(1) == nullptr);
    assert(!store.program(9)->linked);
    assert(store.program(9)->linkGeneration > generation);
    assert(store.uniformLocation(9, "u_color") == -1);
    assert(store.attributeLocation(9, "a_position") == -1);

    // Reattach a fresh vertex shader before a second successful GLES2 link.
    assert(store.createShader(3, ShaderStage::Vertex));
    assert(store.setCompiled(3, true));
    assert(store.attach(9, 3));
    assert(store.markLinked(9, true));
    assert(store.setUniformLocation(9, "u_color", 7));
    assert(store.uniformLocation(9, "u_color") == 7);

    // The program itself remains alive while current, even after glDeleteProgram.
    assert(store.useProgram(9));
    assert(store.currentProgram() == 9);
    assert(store.markProgramDelete(9));
    assert(store.program(9) != nullptr && store.program(9)->deletePending);
    assert(store.currentProgram() == 9);

    // It is destroyed when no longer current; attached shaders are detached,
    // but non-delete-pending shader objects remain valid.
    assert(store.useProgram(0));
    assert(store.currentProgram() == 0);
    assert(store.program(9) == nullptr);
    assert(store.shader(2) != nullptr);
    assert(store.shader(2)->attachedPrograms.empty());
    assert(store.shader(3) != nullptr);
    assert(store.shader(3)->attachedPrograms.empty());

    // A delete-pending shader with no program attachments is collected.
    assert(store.markShaderDelete(2));
    assert(store.shader(2) == nullptr);
    assert(!store.useProgram(9));
}
