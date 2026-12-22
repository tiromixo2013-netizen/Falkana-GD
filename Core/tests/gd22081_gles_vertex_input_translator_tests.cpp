#include "Gd22081GlesVertexInputTranslator.h"

#include <cassert>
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
    Gd22081GlesVertexInputTranslator gl(bridge, names, 12);

    assert(names.reserve(GlObjectNamespace::Buffer, 17));
    gl.vertexAttribPointer(2, 3, Gd22081GlesVertexInputTranslator::Float,
                           false, 12, 17, 24);
    auto state = gl.attribute(2);
    assert(state.defined && state.buffer == 17 && state.size == 3);
    assert(state.type == Gd22081GlesVertexInputTranslator::Float);
    assert(state.stride == 12 && state.byteOffset == 24 && !state.normalized);
    assert(bridge.pending() == 1);

    gl.enableVertexAttribArray(2);
    assert(gl.attribute(2).enabled);
    gl.disableVertexAttribArray(2);
    assert(!gl.attribute(2).enabled);
    assert(bridge.pending() == 3);

    CaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 3);
    assert(sink.commands[0].type == GraphicsCommandType::SetVertexAttribute);
    assert(sink.commands[0].object == 17);
    assert(sink.commands[0].first == 2 && sink.commands[0].count == 3);
    assert(sink.commands[0].format == Gd22081GlesVertexInputTranslator::Float);
    assert(sink.commands[0].args[0] == 0 && sink.commands[0].args[1] == 12);
    assert(sink.commands[0].args[2] == 24);
    assert(sink.commands[1].type == GraphicsCommandType::EnableVertexAttribute);
    assert(sink.commands[1].first == 2);
    assert(sink.commands[2].type == GraphicsCommandType::DisableVertexAttribute);
    assert(sink.commands[2].first == 2);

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
