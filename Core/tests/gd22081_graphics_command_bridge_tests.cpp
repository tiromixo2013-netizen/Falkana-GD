#include "Gd22081GraphicsCommandBridge.h"
#include <cassert>
#include <cstddef>
#include <vector>
using namespace falkana::gd22081;
class RecordingVulkanSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        seen.push_back(command.type); return true;
    }
    std::vector<GraphicsCommandType> seen;
};
int main() {
    GraphicsCommandBridge bridge;
    RecordingVulkanSink vulkan;
    GraphicsCommand create{}; create.type=GraphicsCommandType::CreateBuffer; create.object=7;
    GraphicsCommand upload{}; upload.type=GraphicsCommandType::UploadBuffer; upload.object=7;
    upload.payload.resize(16, std::byte{0x2a});
    GraphicsCommand draw{}; draw.type=GraphicsCommandType::DrawArrays; draw.count=6;
    assert(bridge.submit(std::move(create)));
    assert(bridge.submit(std::move(upload)));
    assert(bridge.submit(std::move(draw)));
    assert(bridge.pending()==3);
    assert(bridge.flush(vulkan));
    assert(bridge.pending()==0);
    assert(vulkan.seen.size()==3);
    assert(vulkan.seen[0]==GraphicsCommandType::CreateBuffer);
    assert(vulkan.seen[1]==GraphicsCommandType::UploadBuffer);
    assert(vulkan.seen[2]==GraphicsCommandType::DrawArrays);
}
