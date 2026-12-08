#include "AxmolTextureCompressionProbe.h"

#include "TextureFormatPolicy.h"
#include "axmol/base/Logging.h"
#include "axmol/rhi/GraphicsCore.h"

#if defined(AX_ENABLE_VK) && AX_ENABLE_VK
#    include "axmol/rhi/vulkan/GraphicsDeviceVK.h"
#endif

namespace falkana::engine {
namespace {

#if defined(AX_ENABLE_VK) && AX_ENABLE_VK
bool supportsSampledTransfer(VkPhysicalDevice physical, VkFormat format) {
    VkFormatProperties properties{};
    vkGetPhysicalDeviceFormatProperties(physical, format, &properties);
    constexpr VkFormatFeatureFlags required =
        VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
    return (properties.optimalTilingFeatures & required) == required;
}
#endif

} // namespace

AxmolTextureCompressionStatus AxmolTextureCompressionProbe::query() {
    TextureCompressionCapabilities capabilities{};
#if defined(AX_ENABLE_VK) && AX_ENABLE_VK
    if (ax::rhi::GraphicsCore::isVulkan()) {
        auto* baseDevice = ax::rhi::GraphicsCore::device();
        if (baseDevice) {
            auto* device = static_cast<ax::rhi::vk::GraphicsDeviceImpl*>(baseDevice);
            const VkPhysicalDevice physical = device->getPhysical();
            if (physical != VK_NULL_HANDLE) {
                capabilities.astcLdr = supportsSampledTransfer(
                    physical, VK_FORMAT_ASTC_6x6_UNORM_BLOCK);
                capabilities.etc2 = supportsSampledTransfer(
                    physical, VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK);
                capabilities.astcLdrSrgb = supportsSampledTransfer(
                    physical, VK_FORMAT_ASTC_6x6_SRGB_BLOCK);
                capabilities.etc2Srgb = supportsSampledTransfer(
                    physical, VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK);
            }
        }
    }
#endif
    const auto selected = TextureFormatPolicy::choose(capabilities);
    AXLOGI("Falkana texture formats: ASTC6x6={} ETC2_RGBA8={} ASTC6x6_sRGB={} ETC2_RGBA8_sRGB={} selected={}",
           capabilities.astcLdr, capabilities.etc2,
           capabilities.astcLdrSrgb, capabilities.etc2Srgb, formatName(selected.format));
    return {capabilities, selected};
}

const char* AxmolTextureCompressionProbe::formatName(TextureFormat format) noexcept {
    switch (format) {
    case TextureFormat::ASTC_6x6_LDR: return "ASTC 6x6 LDR";
    case TextureFormat::ETC2_RGBA8: return "ETC2 RGBA8";
    case TextureFormat::RGBA8: return "RGBA8 fallback";
    }
    return "Unknown";
}

} // namespace falkana::engine
