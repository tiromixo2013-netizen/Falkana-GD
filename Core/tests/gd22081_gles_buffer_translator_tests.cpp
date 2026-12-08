#include "Gd22081GlesBufferTranslator.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace falkana::gd22081;

class CaptureSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        commands.push_back(command);
        return true;
    }
    std::vector<GraphicsCommand> commands;
};

int main() {
    GraphicsCommandBridge bridge;
    GlObjectNameRegistry names;
    Gd22081GlesBufferTranslator gl(bridge, names);

    std::uint32_t buffer = 0;
    gl.genBuffers(1, &buffer);
    assert(buffer != 0);
    assert(names.contains(GlObjectNamespace::Buffer, buffer));

    gl.bindBuffer(Gd22081GlesBufferTranslator::ArrayBuffer, buffer);
    assert(gl.boundArrayBuffer() == buffer);
    assert(bridge.pending() == 0); // GLES permits bind before allocating storage.

    const std::array<std::byte, 4> initial{
        std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}
    };
    gl.bufferData(Gd22081GlesBufferTranslator::ArrayBuffer,
                  static_cast<std::ptrdiff_t>(initial.size()), initial.data(),
                  Gd22081GlesBufferTranslator::DynamicDraw);
    assert(bridge.pending() == 2);

    CaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 2);
    assert(sink.commands[0].type == GraphicsCommandType::CreateBuffer);
    assert(sink.commands[0].object == buffer);
    assert(sink.commands[0].target == Gd22081GlesBufferTranslator::ArrayBuffer);
    assert(sink.commands[0].args[0] == initial.size());
    assert(sink.commands[0].args[1] == Gd22081GlesBufferTranslator::DynamicDraw);
    assert(sink.commands[0].payload.size() == initial.size());
    assert(sink.commands[1].type == GraphicsCommandType::BindArrayBuffer);

    const std::array<std::byte, 2> patch{std::byte{8}, std::byte{9}};
    gl.bufferSubData(Gd22081GlesBufferTranslator::ArrayBuffer, 1, 2, patch.data());
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::UploadBuffer);
    assert(sink.commands.back().byteOffset == 1);
    assert(sink.commands.back().payload.size() == 2);

    gl.bufferSubData(Gd22081GlesBufferTranslator::ArrayBuffer, 3, 2, patch.data());
    assert(gl.getError() == Gd22081GlesBufferTranslator::InvalidValue);
    assert(gl.getError() == Gd22081GlesBufferTranslator::NoError);

    gl.bindBuffer(0xDEADu, buffer);
    assert(gl.getError() == Gd22081GlesBufferTranslator::InvalidEnum);

    gl.deleteBuffers(1, &buffer);
    assert(!names.contains(GlObjectNamespace::Buffer, buffer));
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::DeleteBuffer);

    gl.bufferData(Gd22081GlesBufferTranslator::ArrayBuffer, 4, initial.data(),
                  Gd22081GlesBufferTranslator::StaticDraw);
    assert(gl.getError() == Gd22081GlesBufferTranslator::InvalidOperation);

    return 0;
}
