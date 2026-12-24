#include "Gd22081GlesVertexInputTranslator.h"

#include <cassert>
#include <cstdint>

using namespace falkana::gd22081;

int main() {
    GraphicsCommandBridge bridge;
    GlObjectNameRegistry names;
    Gd22081GlesVertexInputTranslator gl(bridge, names, 12);

    assert(names.reserve(GlObjectNamespace::Buffer, 17));
    gl.vertexAttribPointer(2, 3, Gd22081GlesVertexInputTranslator::Float,
                           false, 12, 17, 24);
    auto state = gl.attribute(2);
    assert(state.defined && state.buffer == 17 && state.size == 3);
    assert(state.type == Gd22081GlesVertexInputTranslator::Float);
    assert(state.stride == 12 && state.byteOffset == 24 && !state.normalized);
    assert(bridge.pending() == 0); // VAO state is retained until a supported draw pipeline consumes it.

    gl.enableVertexAttribArray(2);
    assert(gl.attribute(2).enabled);
    gl.disableVertexAttribArray(2);
    assert(!gl.attribute(2).enabled);
    assert(bridge.pending() == 0);

    GraphicsCommandBridge invalidBridge;
    Gd22081GlesVertexInputTranslator invalid(invalidBridge, names);
    invalid.vertexAttribPointer(0, 3, 0xDEAD, false, 0, 17, 0);
    assert(invalid.getError() == Gd22081GlesVertexInputTranslator::InvalidEnum);
    invalid.vertexAttribPointer(0, 5, Gd22081GlesVertexInputTranslator::Float,
                                false, 0, 17, 0);
    assert(invalid.getError() == Gd22081GlesVertexInputTranslator::InvalidValue);
    invalid.vertexAttribPointer(0, 3, Gd22081GlesVertexInputTranslator::Float,
                                false, 0, 0, 0);
    assert(invalid.getError() == Gd22081GlesVertexInputTranslator::InvalidOperation);
    invalid.vertexAttribPointer(0, 3, Gd22081GlesVertexInputTranslator::Short,
                                false, 3, 17, 0);
    assert(invalid.getError() == Gd22081GlesVertexInputTranslator::InvalidOperation);
    invalid.enableVertexAttribArray(8);
    assert(invalid.getError() == Gd22081GlesVertexInputTranslator::InvalidValue);
    assert(invalidBridge.pending() == 0);
    return 0;
}
