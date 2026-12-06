#include "Gd22081GlBufferApi.h"
#include "Gd22081GlVertexInputApi.h"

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
    Gd22081GlBufferApi buffers(bridge);
    Gd22081GlVertexInputApi vertex(bridge, 8);
    Sink sink;

    installGd22081GlBufferApi(&buffers);
    installGd22081GlVertexInputApi(&vertex, &buffers);

    GlUInt vbo = 0;
    glGenBuffers(1, &vbo);
    assert(vbo != 0);
    glBindBuffer(GL_ARRAY_BUFFER_VALUE, vbo);
    glVertexAttribPointer(2, 3, 0x1406, 0, 20, reinterpret_cast<const void*>(4));
    assert(bridge.pending() == 2); // bind + attribute description
    assert(bridge.flush(sink));
    assert(sink.last.type == GraphicsCommandType::SetVertexAttribute);
    assert(sink.last.object == vbo);
    assert(sink.last.first == 2);
    assert(sink.last.count == 3);
    assert(sink.last.format == 0x1406);
    assert(sink.last.args[0] == 0);
    assert(sink.last.args[1] == 20);
    assert(sink.last.args[2] == 4);

    glEnableVertexAttribArray(2);
    assert(bridge.flush(sink));
    assert(sink.last.type == GraphicsCommandType::EnableVertexAttribute);
    assert(sink.last.object == 2);

    glDisableVertexAttribArray(2);
    assert(bridge.flush(sink));
    assert(sink.last.type == GraphicsCommandType::DisableVertexAttribute);

    glVertexAttribPointer(8, 3, 0x1406, 0, 0, nullptr);
    assert(glGetError() == GL_INVALID_VALUE_VALUE);
    glVertexAttribPointer(1, 3, 0x9999, 0, 0, nullptr);
    assert(glGetError() == GL_INVALID_ENUM_VALUE);
    glVertexAttribPointer(1, 3, 0x1406, 0, 0, nullptr);
    assert(glGetError() == GL_INVALID_OPERATION_VALUE);

    uninstallGd22081GlVertexInputApi(&vertex);
    uninstallGd22081GlBufferApi(&buffers);
    return 0;
}
