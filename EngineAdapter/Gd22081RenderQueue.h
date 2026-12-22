#pragma once

// Ordered command queue for the original Geometry Dash GLES ABI wrappers.
// GLES entry points enqueue translated work; Falkana schedules one callback
// in Axmol's normal render queue. The callback receives Axmol's active RHI
// context and current render target, so it can record through the same frame.

#include "axmol/renderer/Renderer.h"
#include "axmol/rhi/GraphicsContext.h"
#include "axmol/rhi/RenderTarget.h"

#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <utility>

namespace falkana::engine {

class Gd22081RenderQueue final {
public:
    using Command = std::function<void(ax::rhi::GraphicsContext&, ax::rhi::RenderTarget*)>;

    static Gd22081RenderQueue& instance() {
        static Gd22081RenderQueue queue;
        return queue;
    }

    Gd22081RenderQueue(const Gd22081RenderQueue&) = delete;
    Gd22081RenderQueue& operator=(const Gd22081RenderQueue&) = delete;

    bool enqueue(Command command) {
        if (!command)
            return false;
        std::lock_guard<std::mutex> lock(mutex_);
        commands_.emplace_back(std::move(command));
        return true;
    }

    // Schedule at the caller's global-Z position. Axmol flushes earlier
    // commands before invoking this callback, preserving render-queue order.
    void schedule(ax::Renderer& renderer, float globalZOrder = 0.0f) {
        // Axmol's pinned Renderer exposes addCallbackCommand(), not the
        // non-existent addRhiCallbackCommand() API. Resolve the active RHI
        // objects inside the callback so this work stays ordered in Axmol's
        // render queue and uses its current render target.
        renderer.addCallbackCommand(
            [this, &renderer]() {
                auto* context = renderer.getContext();
                if (!context)
                    return;
                drain(*context, renderer.getRenderTarget());
            },
            globalZOrder);
    }

    std::size_t pendingCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return commands_.size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        commands_.clear();
    }

private:
    Gd22081RenderQueue() = default;

    void drain(ax::rhi::GraphicsContext& context, ax::rhi::RenderTarget* target) {
        std::deque<Command> batch;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            batch.swap(commands_);
        }

        // Execute in original enqueue order. Commands enqueued concurrently
        // while this batch runs are retained for the next scheduled callback.
        for (auto& command : batch)
            command(context, target);
    }

    mutable std::mutex mutex_;
    std::deque<Command> commands_;
};

} // namespace falkana::engine
