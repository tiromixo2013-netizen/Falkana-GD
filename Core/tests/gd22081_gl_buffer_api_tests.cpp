#include "Gd22081GlBufferApi.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

using namespace falkana::gd22081;

namespace {
class CaptureSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        commands.push_back(command);
        return true;
    }
    std::vector<GraphicsCommand> commands;
};

void testGenerateBindAllocateAndPartialUpdate() {
    GraphicsCommandBridge bridge;
    Gd22081GlBufferApi api(bridge);
    GlUInt name = 0;
    api.genBuffers(1, &name);
    assert(name != 0);
    api.bindBuffer(GL_ARRAY_BUFFER_VALUE, name);
    const std::uint32_t initial[4] = {10, 20, 30, 40};
    api.bufferData(GL_ARRAY_BUFFER_VALUE, sizeof(initial), initial, GL_DYNAMIC_DRAW_VALUE);
    const std::uint32_t replacement = 99;
    api.bufferSubData(GL_ARRAY_BUFFER_VALUE, sizeof(std::uint32_t),
                      sizeof(replacement), &replacement);
    assert(api.getError() == GL_NO_ERROR_VALUE);

    CaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 3);
    assert(sink.commands[0].type == GraphicsCommandType::BindArrayBuffer);
    assert(sink.commands[1].type == GraphicsCommandType::CreateBuffer);
    assert(sink.commands[1].args[0] == sizeof(initial));
    assert(sink.commands[1].payload.size() == sizeof(initial));
    assert(sink.commands[2].type == GraphicsCommandType::UploadBuffer);
    assert(sink.commands[2].args[0] == 1);
    assert(sink.commands[2].args[1] == sizeof(initial));
    assert(sink.commands[2].args[2] == GL_DYNAMIC_DRAW_VALUE);
    assert(sink.commands[2].payload.size() == sizeof(initial));
    std::uint32_t observed[4]{};
    std::memcpy(observed, sink.commands[2].payload.data(), sizeof(observed));
    assert(observed[0] == 10 && observed[1] == 99 &&
           observed[2] == 30 && observed[3] == 40);
}

void testValidationAndErrorLatch() {
    GraphicsCommandBridge bridge;
    Gd22081GlBufferApi api(bridge);
    api.bindBuffer(0x1234, 1);
    assert(api.getError() == GL_INVALID_ENUM_VALUE);
    assert(api.getError() == GL_NO_ERROR_VALUE);

    GlUInt name = 0;
    api.genBuffers(1, &name);
    api.bindBuffer(GL_ARRAY_BUFFER_VALUE, name);
    const std::uint32_t data[2] = {1, 2};
    api.bufferData(GL_ARRAY_BUFFER_VALUE, sizeof(data), data, GL_STATIC_DRAW_VALUE);
    api.bufferSubData(GL_ARRAY_BUFFER_VALUE, sizeof(data), sizeof(std::uint32_t),
                      &data[0]);
    assert(api.getError() == GL_INVALID_VALUE_VALUE);
}

void testZeroSizeAndDelete() {
    GraphicsCommandBridge bridge;
    Gd22081GlBufferApi api(bridge);
    GlUInt name = 0;
    api.genBuffers(1, &name);
    api.bindBuffer(GL_ELEMENT_ARRAY_BUFFER_VALUE, name);
    api.bufferData(GL_ELEMENT_ARRAY_BUFFER_VALUE, 0, nullptr, GL_STREAM_DRAW_VALUE);
    assert(api.getError() == GL_NO_ERROR_VALUE);
    assert(api.boundBuffer(GL_ELEMENT_ARRAY_BUFFER_VALUE) == name);

    const std::uint32_t values[2] = {1, 2};
    api.bufferData(GL_ELEMENT_ARRAY_BUFFER_VALUE, sizeof(values), values,
                   GL_STREAM_DRAW_VALUE);
    api.deleteBuffers(1, &name);
    assert(api.boundBuffer(GL_ELEMENT_ARRAY_BUFFER_VALUE) == 0);
    assert(api.bufferObjectCount() == 0);

    CaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 4);
    assert(sink.commands[0].type == GraphicsCommandType::BindElementBuffer);
    assert(sink.commands[1].type == GraphicsCommandType::CreateBuffer);
    assert(sink.commands[2].type == GraphicsCommandType::DeleteBuffer);
    assert(sink.commands[2].target == GL_ARRAY_BUFFER_VALUE);
    assert(sink.commands[3].type == GraphicsCommandType::DeleteBuffer);
    assert(sink.commands[3].target == GL_ELEMENT_ARRAY_BUFFER_VALUE);
}

void testStorageRespecificationKeepsBinding() {
    GraphicsCommandBridge bridge;
    Gd22081GlBufferApi api(bridge);
    GlUInt name = 0;
    api.genBuffers(1, &name);
    api.bindBuffer(GL_ARRAY_BUFFER_VALUE, name);
    const std::uint32_t values[2] = {7, 8};
    api.bufferData(GL_ARRAY_BUFFER_VALUE, sizeof(values), values, GL_DYNAMIC_DRAW_VALUE);
    api.bufferData(GL_ARRAY_BUFFER_VALUE, 0, nullptr, GL_DYNAMIC_DRAW_VALUE);
    assert(api.boundBuffer(GL_ARRAY_BUFFER_VALUE) == name);
    api.bufferData(GL_ARRAY_BUFFER_VALUE, sizeof(values), values, GL_DYNAMIC_DRAW_VALUE);
    assert(api.getError() == GL_NO_ERROR_VALUE);

    CaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 5);
    assert(sink.commands[1].type == GraphicsCommandType::CreateBuffer);
    assert(sink.commands[2].type == GraphicsCommandType::DeleteBuffer);
    assert(sink.commands[3].type == GraphicsCommandType::BindArrayBuffer);
    assert(sink.commands[3].object == name);
    assert(sink.commands[4].type == GraphicsCommandType::CreateBuffer);
}

void testOneBufferNameCanServeBothTargets() {
    GraphicsCommandBridge bridge;
    Gd22081GlBufferApi api(bridge);
    GlUInt name = 0;
    api.genBuffers(1, &name);
    api.bindBuffer(GL_ARRAY_BUFFER_VALUE, name);
    const std::uint32_t initial[3] = {3, 5, 7};
    api.bufferData(GL_ARRAY_BUFFER_VALUE, sizeof(initial), initial, GL_DYNAMIC_DRAW_VALUE);

    // OpenGL buffer objects are not permanently typed by their first target.
    api.bindBuffer(GL_ELEMENT_ARRAY_BUFFER_VALUE, name);
    assert(api.getError() == GL_NO_ERROR_VALUE);
    assert(api.boundBuffer(GL_ARRAY_BUFFER_VALUE) == name);
    assert(api.boundBuffer(GL_ELEMENT_ARRAY_BUFFER_VALUE) == name);

    const std::uint32_t replacement = 11;
    api.bufferSubData(GL_ELEMENT_ARRAY_BUFFER_VALUE, sizeof(std::uint32_t),
                      sizeof(replacement), &replacement);
    assert(api.getError() == GL_NO_ERROR_VALUE);

    CaptureSink sink;
    assert(bridge.flush(sink));
    std::size_t vertexCreates = 0;
    std::size_t indexReplacements = 0;
    std::size_t vertexReplacements = 0;
    for (const auto& command : sink.commands) {
        if (command.type == GraphicsCommandType::CreateBuffer &&
            command.target == GL_ARRAY_BUFFER_VALUE)
            ++vertexCreates;
        if (command.type == GraphicsCommandType::UploadBuffer &&
            command.target == GL_ARRAY_BUFFER_VALUE)
            ++vertexReplacements;
        if (command.type == GraphicsCommandType::UploadBuffer &&
            command.target == GL_ELEMENT_ARRAY_BUFFER_VALUE)
            ++indexReplacements;
    }
    assert(vertexCreates == 1);
    // Binding the second target materializes its view from the same shadow;
    // the later sub-data update is then broadcast to both target views.
    assert(indexReplacements == 2);
    assert(vertexReplacements == 2);
}

void testFirstDataAllocationAndInvalidUsage() {
    GraphicsCommandBridge bridge;
    Gd22081GlBufferApi api(bridge);
    GlUInt name = 0;
    api.genBuffers(1, &name);
    api.bindBuffer(GL_ARRAY_BUFFER_VALUE, name);
    api.bufferData(GL_ARRAY_BUFFER_VALUE, 8, nullptr, 0xDEAD);
    assert(api.getError() == GL_INVALID_ENUM_VALUE);
    api.bufferData(GL_ARRAY_BUFFER_VALUE, 8, nullptr, GL_STATIC_DRAW_VALUE);
    assert(api.getError() == GL_NO_ERROR_VALUE);
    CaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 2);
    assert(sink.commands[1].type == GraphicsCommandType::CreateBuffer);
    assert(sink.commands[1].payload.empty());
}
}

int main() {
    static_assert(sizeof(GlSize) == sizeof(void*));
    static_assert(std::is_same_v<decltype(&glGenBuffers), void (*)(GlInt, GlUInt*)>);
    static_assert(std::is_same_v<decltype(&glDeleteBuffers), void (*)(GlInt, const GlUInt*)>);
    static_assert(std::is_same_v<decltype(&glBindBuffer), void (*)(GlEnum, GlUInt)>);
    static_assert(std::is_same_v<decltype(&glBufferData), void (*)(GlEnum, GlSize, const void*, GlEnum)>);
    static_assert(std::is_same_v<decltype(&glBufferSubData), void (*)(GlEnum, GlSize, GlSize, const void*)>);
    static_assert(std::is_same_v<decltype(&glGetError), GlEnum (*)()>);
    testGenerateBindAllocateAndPartialUpdate();
    testValidationAndErrorLatch();
    testZeroSizeAndDelete();
    testStorageRespecificationKeepsBinding();
    testFirstDataAllocationAndInvalidUsage();
    testOneBufferNameCanServeBothTargets();
    return 0;
}
