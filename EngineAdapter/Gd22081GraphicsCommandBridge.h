#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <utility>
#include <vector>

namespace falkana::gd22081 {
enum class GraphicsCommandType : std::uint8_t {
    CreateBuffer, DeleteBuffer, UploadBuffer, BindArrayBuffer,
    BindElementBuffer, DrawArrays, DrawElements
};
struct GraphicsCommand {
    GraphicsCommandType type{};
    std::uint32_t object{}, target{}, format{}, count{}, first{}, indexType{};
    std::size_t byteOffset{};
    std::vector<std::byte> payload;
};
class VulkanCommandSink {
public:
    virtual ~VulkanCommandSink() = default;
    virtual bool executeVulkan(const GraphicsCommand& command) = 0;
};
class GraphicsCommandBridge final {
public:
    bool submit(GraphicsCommand command) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.emplace_back(std::move(command));
        return true;
    }
    bool flush(VulkanCommandSink& sink) {
        std::deque<GraphicsCommand> batch;
        { std::lock_guard<std::mutex> lock(mutex_); batch.swap(queue_); }
        for (std::size_t i = 0; i < batch.size(); ++i) {
            if (!sink.executeVulkan(batch[i])) {
                std::lock_guard<std::mutex> lock(mutex_);
                while (!batch.empty()) {
                    queue_.emplace_front(std::move(batch.back()));
                    batch.pop_back();
                }
                return false;
            }
        }
        return true;
    }
    std::size_t pending() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
private:
    mutable std::mutex mutex_;
    std::deque<GraphicsCommand> queue_;
};
} // namespace falkana::gd22081
