#include "Gd22081GraphicsCommandBridge.h"

#include <cassert>
#include <cstddef>
#include <vector>

using namespace falkana::gd22081;

class RecordingVulkanSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type);
        return true;
    }
    std::vector<GraphicsCommandType> seen;
};

class FailOnceVulkanSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type);
        if (failNext) {
            failNext = false;
            return false;
        }
        return true;
    }
    bool failNext{true};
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

    // The sink rejects the first command. The bridge must retain the complete
    // unexecuted batch, preserving FIFO order for a later retry.
    assert(!bridge.flush(vulkan));
    assert(bridge.pending() == 3);
    assert(vulkan.seen.size() == 1);
    assert(vulkan.seen[0] == GraphicsCommandType::CreateBuffer);

    assert(bridge.flush(vulkan));
    assert(bridge.pending() == 0);
    assert(vulkan.seen.size() == 4);
    assert(vulkan.seen[1] == GraphicsCommandType::CreateBuffer);
    assert(vulkan.seen[2] == GraphicsCommandType::UploadBuffer);
    assert(vulkan.seen[3] == GraphicsCommandType::DrawArrays);
}

int main() {
    testFifoHandoff();
    testFailedCommandAndTailAreRetriedWithoutReplayingSuccesses();
}
