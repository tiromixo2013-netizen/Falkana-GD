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

    // Deleting an attached shader is deferred until it is detached.
    assert(store.markShaderDelete(1));
    assert(store.shader(1) != nullptr && store.shader(1)->deletePending);
    assert(store.detach(9, 1));
    assert(store.shader(1) == nullptr);
    assert(!store.program(9)->linked);
    assert(store.program(9)->linkGeneration > generation);

    assert(store.markProgramDelete(9));
    assert(store.program(9) != nullptr); // fragment still attached
    assert(store.detach(9, 2));
    // Program deletion is pending; no attached shaders remain. This model
    // leaves final program destruction to the explicit delete/finalize layer.
    assert(store.program(9) != nullptr);
}
