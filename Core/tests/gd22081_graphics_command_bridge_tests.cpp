#include "Gd22081GraphicsCommandBridge.h"
#include "Gd22081GlesVertexFormat.h"

#include <cassert>
#include <cstddef>
#include <vector>

using namespace falkana::gd22081;

class RecordingVulkanSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type);
        commands.push_back(command);
        return true;
    }
    std::vector<GraphicsCommandType> seen;
    std::vector<GraphicsCommand> commands;
};

static GraphicsCommand makeCommand(GraphicsCommandType type);

class EnqueueWhileFailingSink final : public VulkanCommandSink {
public:
    explicit EnqueueWhileFailingSink(GraphicsCommandBridge& bridge) : bridge_(bridge) {}
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type);
        if (!failed_) {
            failed_ = true;
            assert(bridge_.submit(makeCommand(GraphicsCommandType::Clear)));
            return false;
        }
        return true;
    }
    GraphicsCommandBridge& bridge_;
    bool failed_{false};
    std::vector<GraphicsCommandType> seen;
};

class FailOnceVulkanSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type);
        ++calls;
        if (calls == 2) return false;
        return true;
    }
    unsigned calls{};
    std::vector<GraphicsCommandType> seen;
};

static GraphicsCommand makeCommand(GraphicsCommandType type) {
    GraphicsCommand command{};
    command.type = type;
    return command;
}

static void testFifoHandoff() {
    GraphicsCommandBridge bridge;
    RecordingVulkanSink vulkan;

    auto create = makeCommand(GraphicsCommandType::CreateBuffer);
    create.object = 7;
    auto upload = makeCommand(GraphicsCommandType::UploadBuffer);
    upload.object = 7;
    upload.payload.resize(16, std::byte{0x2a});
    auto draw = makeCommand(GraphicsCommandType::DrawArrays);
    draw.count = 6;

    assert(bridge.submit(std::move(create)));
    assert(bridge.submit(std::move(upload)));
    assert(bridge.submit(std::move(draw)));
    assert(bridge.pending() == 3);
    assert(bridge.flush(vulkan));
    assert(bridge.pending() == 0);
    assert(vulkan.seen.size() == 3);
    assert(vulkan.seen[0] == GraphicsCommandType::CreateBuffer);
    assert(vulkan.seen[1] == GraphicsCommandType::UploadBuffer);
    assert(vulkan.seen[2] == GraphicsCommandType::DrawArrays);
}

static void testFailedCommandAndTailAreRetriedWithoutReplayingSuccesses() {
    GraphicsCommandBridge bridge;
    FailOnceVulkanSink vulkan;

    assert(bridge.submit(makeCommand(GraphicsCommandType::CreateBuffer)));
    assert(bridge.submit(makeCommand(GraphicsCommandType::UploadBuffer)));
    assert(bridge.submit(makeCommand(GraphicsCommandType::DrawArrays)));

    // The first command succeeds and the second fails. Only the failed command
    // and its tail must be retained; already executed work must not be replayed.
    assert(!bridge.flush(vulkan));
    assert(bridge.pending() == 2);
    assert(vulkan.seen.size() == 2);
    assert(vulkan.seen[0] == GraphicsCommandType::CreateBuffer);
    assert(vulkan.seen[1] == GraphicsCommandType::UploadBuffer);

    assert(bridge.flush(vulkan));
    assert(bridge.pending() == 0);
    assert(vulkan.seen.size() == 4);
    assert(vulkan.seen[2] == GraphicsCommandType::UploadBuffer);
    assert(vulkan.seen[3] == GraphicsCommandType::DrawArrays);
}

static void testFailedTailStaysAheadOfCommandsSubmittedDuringFlush() {
    GraphicsCommandBridge bridge;
    EnqueueWhileFailingSink sink(bridge);
    assert(bridge.submit(makeCommand(GraphicsCommandType::CreateBuffer)));
    assert(bridge.submit(makeCommand(GraphicsCommandType::DrawArrays)));

    assert(!bridge.flush(sink));
    assert(bridge.pending() == 3);
    assert(bridge.flush(sink));
    assert(sink.seen.size() == 4);
    assert(sink.seen[0] == GraphicsCommandType::CreateBuffer);
    assert(sink.seen[1] == GraphicsCommandType::CreateBuffer);
    assert(sink.seen[2] == GraphicsCommandType::DrawArrays);
    assert(sink.seen[3] == GraphicsCommandType::Clear);
}

static void testAtomicBatchSubmissionPreservesFifoOrder() {
    GraphicsCommandBridge bridge;
    RecordingVulkanSink vulkan;
    std::vector<GraphicsCommand> batch;
    batch.push_back(makeCommand(GraphicsCommandType::CreateTexture));
    batch.push_back(makeCommand(GraphicsCommandType::UploadTexture));
    assert(bridge.submitBatch(std::move(batch)));
    assert(bridge.pending() == 2);
    assert(bridge.flush(vulkan));
    assert(vulkan.seen.size() == 2);
    assert(vulkan.seen[0] == GraphicsCommandType::CreateTexture);
    assert(vulkan.seen[1] == GraphicsCommandType::UploadTexture);
}

static void testQueuedProgramAndVertexSnapshotLifetime() {
    GraphicsCommandBridge bridge;
    RecordingVulkanSink sink;
    auto program = std::make_shared<int>(77);
    std::weak_ptr<int> weakProgram = program;
    auto use = makeCommand(GraphicsCommandType::UseProgram);
    use.object = 9;
    use.retainedObject = program;
    use.vertexAttributeCount = 1;
    use.vertexAttributes[0] = {4, 2, 0x1406, 16, 8, false, true, true};
    assert(bridge.submit(std::move(use)));
    program.reset();
    assert(!weakProgram.expired());
    assert(bridge.flush(sink));
    sink.commands.clear();
    assert(weakProgram.expired());
    assert(sink.seen.size() == 1 && sink.seen[0] == GraphicsCommandType::UseProgram);
}

static void testDrawAndUniformCommandsPreserveTheirPayloads() {
    GraphicsCommandBridge bridge;
    RecordingVulkanSink sink;
    auto draw = makeCommand(GraphicsCommandType::DrawArrays);
    draw.target = 0x0004;
    draw.first = 3;
    draw.count = 6;
    draw.vertexAttributeCount = 1;
    draw.vertexAttributes[0] = {12, 2, 0x1406, 16, 8, false, true, true};
    auto uniform = makeCommand(GraphicsCommandType::SetUniform);
    uniform.object = 21;
    uniform.first = 5;
    uniform.payload.resize(sizeof(float) * 4, std::byte{0x3f});
    assert(bridge.submit(std::move(draw)));
    assert(bridge.submit(std::move(uniform)));
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 2);
    assert(sink.commands[0].vertexAttributes[0].buffer == 12);
    assert(sink.commands[0].vertexAttributes[0].byteOffset == 8);
    assert(sink.commands[1].object == 21 && sink.commands[1].first == 5);
    assert(sink.commands[1].payload.size() == sizeof(float) * 4);
}

static void testGlesVertexScalarConversions() {
    const std::int8_t signedByte = -127;
    const std::uint8_t unsignedByte = 255;
    const std::int16_t signedShort = -16384;
    const std::uint16_t unsignedShort = 32768;
    const std::int32_t fixed = 98304;
    float value = 0.f;
    assert(Gd22081GlesVertexFormat::decodeScalar(&signedByte, 0x1400, true, value));
    assert(value == -1.f);
    assert(Gd22081GlesVertexFormat::decodeScalar(&unsignedByte, 0x1401, true, value));
    assert(value == 1.f);
    assert(Gd22081GlesVertexFormat::decodeScalar(&signedShort, 0x1402, true, value));
    assert(value < -0.49f && value > -0.51f);
    assert(Gd22081GlesVertexFormat::decodeScalar(&unsignedShort, 0x1403, true, value));
    assert(value > 0.49f && value < 0.51f);
    assert(Gd22081GlesVertexFormat::decodeScalar(&fixed, 0x140C, false, value));
    assert(value == 1.5f);
    assert(!Gd22081GlesVertexFormat::decodeScalar(&fixed, 0xDEAD, false, value));
}

static void testGlesUnsignedByteAndTriangleFanIndices() {
    const std::uint8_t fan[] = {2, 5, 7, 9};
    std::vector<std::uint32_t> indices;
    std::uint32_t maxIndex = 0;
    assert(Gd22081GlesIndexFormat::decode(
        std::span<const std::byte>(reinterpret_cast<const std::byte*>(fan), sizeof(fan)),
        0x1401, 4, true, indices, maxIndex));
    assert((indices == std::vector<std::uint32_t>{2, 5, 7, 2, 7, 9}));
    assert(maxIndex == 9);

    const std::uint16_t triangles[] = {4, 8, 12};
    assert(Gd22081GlesIndexFormat::decode(
        std::span<const std::byte>(reinterpret_cast<const std::byte*>(triangles), sizeof(triangles)),
        0x1403, 3, false, indices, maxIndex));
    assert((indices == std::vector<std::uint32_t>{4, 8, 12}));
    assert(maxIndex == 12);
    assert(!Gd22081GlesIndexFormat::decode({}, 0x1405, 0, false, indices, maxIndex));
}

int main() {
    testFifoHandoff();
    testFailedCommandAndTailAreRetriedWithoutReplayingSuccesses();
    testAtomicBatchSubmissionPreservesFifoOrder();
    testFailedTailStaysAheadOfCommandsSubmittedDuringFlush();
    testQueuedProgramAndVertexSnapshotLifetime();
    testDrawAndUniformCommandsPreserveTheirPayloads();
    testGlesVertexScalarConversions();
    testGlesUnsignedByteAndTriangleFanIndices();
}
