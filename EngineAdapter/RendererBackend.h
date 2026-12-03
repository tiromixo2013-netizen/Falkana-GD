#pragma once

#include <cstdint>

namespace falkana::engine {

enum class RendererBackend : std::uint8_t {
    Auto,
    Vulkan,
    OpenGLES
};

struct RendererCapabilities {
    bool vulkanCompiled{false};
    bool vulkanRuntimeAvailable{false};
    std::uint32_t vulkanApiVersion{0}; // Vulkan packed API version, supplied by runtime probe.
    bool openGLESCompiled{false};
    bool openGLESRuntimeAvailable{false};
    int openGLESMajor{0};
    int openGLESMinor{0};
};

enum class BackendAvailability : std::uint8_t {
    Available,
    NotCompiled,
    NotSupportedByDevice
};

constexpr bool supportsVulkan11(std::uint32_t apiVersion) noexcept {
    // VK_API_VERSION_1_1 is encoded as (1 << 22) | (1 << 12).
    constexpr std::uint32_t Vulkan11 = (1u << 22) | (1u << 12);
    return apiVersion >= Vulkan11;
}

inline BackendAvailability checkBackend(RendererBackend backend,
                                        const RendererCapabilities& caps) noexcept {
    if (backend == RendererBackend::Vulkan) {
        if (!caps.vulkanCompiled) return BackendAvailability::NotCompiled;
        if (!caps.vulkanRuntimeAvailable || !supportsVulkan11(caps.vulkanApiVersion))
            return BackendAvailability::NotSupportedByDevice;
        return BackendAvailability::Available;
    }
    if (backend == RendererBackend::OpenGLES) {
        if (!caps.openGLESCompiled) return BackendAvailability::NotCompiled;
        if (!caps.openGLESRuntimeAvailable || caps.openGLESMajor < 3)
            return BackendAvailability::NotSupportedByDevice;
        return BackendAvailability::Available;
    }
    return BackendAvailability::NotSupportedByDevice;
}

} // namespace falkana::engine
