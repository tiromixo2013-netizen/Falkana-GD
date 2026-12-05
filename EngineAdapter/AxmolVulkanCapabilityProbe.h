#pragma once

namespace falkana::engine {

class AxmolVulkanCapabilityProbe {
public:
    // Read-only diagnostic of the active Vulkan physical device. Never enables
    // extensions or changes Axmol's already-created VkDevice.
    static void logActiveDevice();
};

} // namespace falkana::engine
