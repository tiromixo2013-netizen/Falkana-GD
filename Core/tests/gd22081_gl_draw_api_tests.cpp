#include "Gd22081GlDrawApi.h"
#include "Gd22081GlBufferApi.h"

#include <cassert>

using namespace falkana::gd22081;

struct Sink final : VulkanCommandSink {
    GraphicsCommand last{};
    unsigned calls{};
    bool executeVulkan(const GraphicsCommand& command) override {
        last = command;
        ++calls;
        return true;
    }
};

int main() {
    GraphicsCommandBridge bridge;
    Gd22081GlDrawApi api(bridge);
    Sink sink;

    assert(api.drawArrays(0x0004, 2, 6));
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.calls == 1);
    assert(sink.last.type == GraphicsCommandType::DrawArrays);
    assert(sink.last.format == 0x0004);
    assert(sink.last.first == 2);
    assert(sink.last.count == 6);

    assert(api.drawElements(0x0004, 12, 0x1403, 4, 9));
    assert(bridge.flush(sink));
    assert(sink.calls == 2);
    assert(sink.last.type == GraphicsCommandType::DrawElements);
    assert(sink.last.object == 9);
    assert(sink.last.indexType == 0x1403);
    assert(sink.last.byteOffset == 4);

    assert(!api.drawArrays(0x9999, 0, 3));
    assert(api.getError() == 0x0500);
    assert(api.getError() == 0);

    assert(!api.drawElements(0x0004, 3, 0x1403, 1, 9));
    assert(api.getError() == 0x0502);
    assert(!api.drawElements(0x0004, 3, 0x1403, 0, 0));
    assert(api.getError() == 0x0502);

    // Exercise the exact exported GLES ABI used by the original ELF imports.
    Gd22081GlBufferApi buffers(bridge);
    installGd22081GlBufferApi(&buffers);
    installGd22081GlDrawApi(&api, &buffers);
    GlUInt elementName = 0;
    buffers.genBuffers(1, &elementName);
    buffers.bindBuffer(GL_ELEMENT_ARRAY_BUFFER_VALUE, elementName);
    glDrawArrays(0x0004, 1, 3);
    assert(bridge.flush(sink));
    assert(sink.last.type == GraphicsCommandType::DrawArrays);
    glDrawElements(0x0004, 3, 0x1403, reinterpret_cast<const void*>(2));
    assert(bridge.flush(sink));
    assert(sink.last.type == GraphicsCommandType::DrawElements);
    assert(sink.last.object == elementName);
    assert(sink.last.byteOffset == 2);
    glDrawElements(0x0004, 3, 0x1403, reinterpret_cast<const void*>(1));
    assert(glGetError() == 0x0502);
    uninstallGd22081GlDrawApi(&api);
    uninstallGd22081GlBufferApi(&buffers);
    return 0;
}
