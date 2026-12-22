#pragma once

// Connects the typed Geometry Dash command bridge to Axmol's ordered RHI
// callback. The executor is the only layer allowed to encode native Vulkan
// work; it receives the active frame context and render target.

#include "Gd22081GraphicsCommandBridge.h"
#include "Gd22081RenderQueue.h"

namespace falkana::engine {

class Gd22081AxmolVulkanExecutor {
public:
    virtual ~Gd22081AxmolVulkanExecutor() = default;
    virtual bool encodeVulkan(ax::rhi::GraphicsContext& context,
                              ax::rhi::RenderTarget* target,
                              const falkana::gd22081::GraphicsCommand& command) = 0;
};

class Gd22081GraphicsBridgeRenderHook final {
public:
    // Call once for each frame in which bridge commands may be pending.
    // bridge and executor must outlive the scheduled render callback.
    // If encoding fails, GraphicsCommandBridge retains the failed command and
    // its tail; scheduleFrame must be called again on a later frame to retry.
    static bool scheduleFrame(ax::Renderer& renderer,
                              falkana::gd22081::GraphicsCommandBridge& bridge,
                              Gd22081AxmolVulkanExecutor& executor,
                              float globalZOrder = 0.0f) {
        const bool queued = Gd22081RenderQueue::instance().enqueue(
            [&bridge, &executor](ax::rhi::GraphicsContext& context,
                                 ax::rhi::RenderTarget* target) {
                class FrameSink final : public falkana::gd22081::VulkanCommandSink {
                public:
                    FrameSink(ax::rhi::GraphicsContext& context,
                              ax::rhi::RenderTarget* target,
                              Gd22081AxmolVulkanExecutor& executor)
                        : context_(context), target_(target), executor_(executor) {}

                    bool executeVulkan(
                        const falkana::gd22081::GraphicsCommand& command) override {
                        return executor_.encodeVulkan(context_, target_, command);
                    }

                private:
                    ax::rhi::GraphicsContext& context_;
                    ax::rhi::RenderTarget* target_;
                    Gd22081AxmolVulkanExecutor& executor_;
                } sink(context, target, executor);

                (void)bridge.flush(sink);
            });

        if (queued)
            Gd22081RenderQueue::instance().schedule(renderer, globalZOrder);
        return queued;
    }
};

} // namespace falkana::engine
