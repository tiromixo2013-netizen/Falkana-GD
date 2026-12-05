#pragma once

// Captures the engine-owned Vulkan device so a future original-GD graphics
// compatibility layer can share Axmol's device instead of creating a second
// Vulkan device. This does not yet provide command-buffer ordering or GLES
// command translation.

#include "axmol/rhi/VulkanInterop.h"
#include "Gd22081GlesAbi.h"

#include <mutex>

namespace falkana::engine {

class Gd22081VulkanBindingCapture final : public ax::rhi::VulkanInterop {
public:
    static Gd22081VulkanBindingCapture& instance() {
        static Gd22081VulkanBindingCapture value;
        return value;
    }

    void setVulkanBinding(const ax::rhi::VulkanBinding& binding) override {
        std::lock_guard<std::mutex> lock(mutex_);
        binding_ = binding;
        available_ = binding.instance != VK_NULL_HANDLE &&
                     binding.physicalDevice != VK_NULL_HANDLE &&
                     binding.device != VK_NULL_HANDLE &&
                     binding.graphicsQueue != VK_NULL_HANDLE &&
                     binding.graphicsQueueFamily != UINT32_MAX;
    }

    void clearVulkanBinding() override {
        std::lock_guard<std::mutex> lock(mutex_);
        binding_ = {};
        available_ = false;
    }

    bool getBinding(ax::rhi::VulkanBinding& out) const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!available_)
            return false;
        out = binding_;
        return true;
    }

private:
    Gd22081VulkanBindingCapture() = default;
    Gd22081VulkanBindingCapture(const Gd22081VulkanBindingCapture&) = delete;
    Gd22081VulkanBindingCapture& operator=(const Gd22081VulkanBindingCapture&) = delete;

    mutable std::mutex mutex_;
    ax::rhi::VulkanBinding binding_{};
    bool available_{false};
};

} // namespace falkana::engine
