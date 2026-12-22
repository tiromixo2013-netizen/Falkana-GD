#include "Gd22081GraphicsCommandBridge.h"

#include <cassert>
#include <cstddef>
#include <stdexcept>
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


class ThrowOnSecondSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type);
        if (++calls == 2)
            throw std::runtime_error("simulated executor failure");
        return true;
    }
    unsigned calls{};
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


static void testExecutorExceptionRetainsFailedCommandAndTail() {
    GraphicsCommandBridge bridge;
    ThrowOnSecondSink throwing;
    assert(bridge.submit(makeCommand(GraphicsCommandType::CreateBuffer)));
    assert(bridge.submit(makeCommand(GraphicsCommandType::UploadBuffer)));
    assert(bridge.submit(makeCommand(GraphicsCommandType::DrawArrays)));

    assert(!bridge.flush(throwing));
    assert(bridge.pending() == 2);
    assert(throwing.seen.size() == 2);
    assert(throwing.seen[0] == GraphicsCommandType::CreateBuffer);
    assert(throwing.seen[1] == GraphicsCommandType::UploadBuffer);

    RecordingVulkanSink retry;
    assert(bridge.flush(retry));
    assert(retry.seen.size() == 2);
    assert(retry.seen[0] == GraphicsCommandType::UploadBuffer);
    assert(retry.seen[1] == GraphicsCommandType::DrawArrays);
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

int main() {
    testFifoHandoff();
    testExecutorExceptionRetainsFailedCommandAndTail();
    testFailedCommandAndTailAreRetriedWithoutReplayingSuccesses();
    testAtomicBatchSubmissionPreservesFifoOrder();
    testFailedTailStaysAheadOfCommandsSubmittedDuringFlush();
}
