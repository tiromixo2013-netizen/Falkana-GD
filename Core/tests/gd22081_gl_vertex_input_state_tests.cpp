#include "Gd22081GlVertexInputState.h"

#include <cassert>

using namespace falkana::engine;

int main() {
    Gd22081GlVertexInputState state(8);
    assert(state.setPointer(3, 17, 2, 0x1406, true, 16, 4));
    assert(state.configuredCount() == 1);

    Gd22081VertexAttributeState attr{};
    assert(state.get(3, attr));
    assert(attr.bufferName == 17);
    assert(attr.componentCount == 2);
    assert(attr.componentType == 0x1406);
    assert(attr.normalized);
    assert(attr.stride == 16);
    assert(attr.byteOffset == 4);
    assert(attr.configured);
    assert(!attr.enabled);

    assert(state.setEnabled(3, true));
    assert(state.setPointer(3, 19, 4, 0x1401, false, 8, 2));
    assert(state.get(3, attr));
    assert(attr.enabled); // glVertexAttribPointer does not reset enable state.
    assert(attr.bufferName == 19);
    assert(attr.componentCount == 4);
    assert(attr.componentType == 0x1401);
    assert(!attr.normalized);
    assert(attr.stride == 8);
    assert(attr.byteOffset == 2);

    assert(!state.setPointer(8, 19, 4, 0x1406, false, 0, 0));
    assert(!state.setPointer(2, 0, 4, 0x1406, false, 0, 0));
    assert(!state.setPointer(2, 19, 5, 0x1406, false, 0, 0));
    assert(!state.setPointer(2, 19, 4, 0x9999, false, 0, 0));
    assert(!state.setPointer(2, 19, 2, 0x1403, false, 3, 1));

    state.detachBuffer(19);
    assert(state.get(3, attr));
    assert(!attr.configured);
    assert(!attr.enabled);
    assert(attr.bufferName == 0);

    state.clear();
    assert(state.configuredCount() == 0);
    assert(!state.get(3, attr));
    return 0;
}
