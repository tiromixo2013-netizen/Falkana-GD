#include "AxmolVulkanCapabilityProbe.h"

#include "axmol/base/Logging.h"
#include "axmol/rhi/GraphicsCore.h"

#if defined(AX_ENABLE_VK) && AX_ENABLE_VK
#    include "axmol/rhi/vulkan/GraphicsDeviceVK.h"
#    include <algorithm>
#    include <array>
#    include <string>
#    include <vector>
#endif

namespace falkana::engine {

void AxmolVulkanCapabilityProbe::logActiveDevice() {
#if defined(AX_ENABLE_VK) && AX_ENABLE_VK
    if (!ax::rhi::GraphicsCore::isVulkan()) {
        AXLOGW("Falkana Vulkan probe: active backend is not Vulkan");
        return;
    }

    auto* baseDevice = ax::rhi::GraphicsCore::device();
    if (!baseDevice) {
        AXLOGW("Falkana Vulkan probe: Axmol graphics device is null");
        return;
    }

    // GraphicsCore::isVulkan() guarantees the concrete backend type here.
    auto* device = static_cast<ax::rhi::vk::GraphicsDeviceImpl*>(baseDevice);
    const VkPhysicalDevice physical = device->getPhysical();
    if (physical == VK_NULL_HANDLE) {
        AXLOGW("Falkana Vulkan probe: physical device handle is null");
        return;
    }

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(physical, &properties);
    AXLOGI("Falkana Vulkan device: {} vendor=0x{:04x} device=0x{:04x} api={}.{}.{} driverVersion={}",
           properties.deviceName, properties.vendorID, properties.deviceID,
           VK_VERSION_MAJOR(properties.apiVersion), VK_VERSION_MINOR(properties.apiVersion),
           VK_VERSION_PATCH(properties.apiVersion), properties.driverVersion);

    uint32_t extensionCount = 0;
    VkResult result = vkEnumerateDeviceExtensionProperties(physical, nullptr, &extensionCount, nullptr);
    if (result != VK_SUCCESS) {
        AXLOGW("Falkana Vulkan probe: extension count query failed ({})", static_cast<int>(result));
        return;
    }
    std::vector<VkExtensionProperties> extensions(extensionCount);
    result = vkEnumerateDeviceExtensionProperties(physical, nullptr, &extensionCount, extensions.data());
    if (result != VK_SUCCESS) {
        AXLOGW("Falkana Vulkan probe: extension enumeration failed ({})", static_cast<int>(result));
        return;
    }
    const auto hasExtension = [&](const char* name) {
        return std::any_of(extensions.begin(), extensions.end(), [&](const auto& extension) {
            return std::string(extension.extensionName) == name;
        });
    };
    const std::array<const char*, 9> interestingExtensions = {
        "VK_QCOM_tile_properties",
        "VK_QCOM_tile_shading",
        "VK_QCOM_render_pass_store_ops",
        "VK_QCOM_render_pass_shader_resolve",
        "VK_QCOM_fragment_density_map",
        "VK_KHR_dynamic_rendering_local_read",
        "VK_EXT_subpass_merge_feedback",
        "VK_KHR_synchronization2",
        "VK_KHR_timeline_semaphore"
    };
    for (const char* name : interestingExtensions)
        AXLOGI("Falkana Vulkan extension {}: {}", name, hasExtension(name) ? "present" : "absent");

    VkPhysicalDeviceFeatures2 coreFeatures{};
    coreFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    vkGetPhysicalDeviceFeatures2(physical, &coreFeatures);
    AXLOGI("Falkana Vulkan core features: geometryShader={} tessellationShader={} samplerAnisotropy={} shaderStorageImageExtendedFormats={} multiDrawIndirect={}",
           coreFeatures.features.geometryShader, coreFeatures.features.tessellationShader,
           coreFeatures.features.samplerAnisotropy, coreFeatures.features.shaderStorageImageExtendedFormats,
           coreFeatures.features.multiDrawIndirect);

#if defined(VK_QCOM_tile_shading)
    if (hasExtension("VK_QCOM_tile_properties") && hasExtension("VK_QCOM_tile_shading")) {
        VkPhysicalDeviceTileShadingFeaturesQCOM tileFeatures{};
        tileFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_SHADING_FEATURES_QCOM;
        VkPhysicalDeviceFeatures2 tileFeatureQuery{};
        tileFeatureQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        tileFeatureQuery.pNext = &tileFeatures;
        vkGetPhysicalDeviceFeatures2(physical, &tileFeatureQuery);
        AXLOGI("Falkana QCOM tile features: base={} fragment={} color={} depth={} input={} sampled={} dispatchTile={} apron={} imageProcessing={}",
               tileFeatures.tileShading, tileFeatures.tileShadingFragmentStage,
               tileFeatures.tileShadingColorAttachments, tileFeatures.tileShadingDepthAttachments,
               tileFeatures.tileShadingInputAttachments, tileFeatures.tileShadingSampledAttachments,
               tileFeatures.tileShadingDispatchTile, tileFeatures.tileShadingApron,
               tileFeatures.tileShadingImageProcessing);

        VkPhysicalDeviceTileShadingPropertiesQCOM tileProperties{};
        tileProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_SHADING_PROPERTIES_QCOM;
        VkPhysicalDeviceProperties2 tilePropertyQuery{};
        tilePropertyQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        tilePropertyQuery.pNext = &tileProperties;
        vkGetPhysicalDeviceProperties2(physical, &tilePropertyQuery);
        AXLOGI("Falkana QCOM tile properties: granularity={}x{} maxApron={} preferNonCoherent={} maxRate={}x{}",
               tileProperties.tileGranularity.width, tileProperties.tileGranularity.height,
               tileProperties.maxApronSize, tileProperties.preferNonCoherent,
               tileProperties.maxTileShadingRate.width, tileProperties.maxTileShadingRate.height);
    } else {
        AXLOGI("Falkana QCOM tile feature query: skipped (extension/dependency absent)");
    }
#else
    AXLOGI("Falkana QCOM tile feature query: unavailable in pinned Vulkan headers");
#endif

    uint32_t queueCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &queueCount, nullptr);
    std::vector<VkQueueFamilyProperties> queues(queueCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &queueCount, queues.data());
    for (uint32_t i = 0; i < queueCount; ++i) {
        const auto flags = queues[i].queueFlags;
        AXLOGI("Falkana Vulkan queue[{}]: count={} graphics={} compute={} transfer={}", i,
               queues[i].queueCount, (flags & VK_QUEUE_GRAPHICS_BIT) != 0,
               (flags & VK_QUEUE_COMPUTE_BIT) != 0, (flags & VK_QUEUE_TRANSFER_BIT) != 0);
    }

    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physical, &memory);
    uint32_t deviceLocalCount = 0;
    uint32_t lazyCount = 0;
    for (uint32_t i = 0; i < memory.memoryTypeCount; ++i) {
        const auto& type = memory.memoryTypes[i];
        const auto flags = type.propertyFlags;
        if ((flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0) ++deviceLocalCount;
        if ((flags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) != 0) ++lazyCount;
        AXLOGI("Falkana Vulkan memory type[{}]: heap={} deviceLocal={} hostVisible={} hostCoherent={} hostCached={} lazilyAllocated={}",
               i, type.heapIndex,
               (flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0,
               (flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0,
               (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0,
               (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) != 0,
               (flags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) != 0);
    }
    AXLOGI("Falkana Vulkan memory summary: heaps={} types={} deviceLocalTypes={} lazilyAllocatedTypes={}",
           memory.memoryHeapCount, memory.memoryTypeCount, deviceLocalCount, lazyCount);
    for (uint32_t i = 0; i < memory.memoryHeapCount; ++i) {
        const auto& heap = memory.memoryHeaps[i];
        AXLOGI("Falkana Vulkan heap[{}]: sizeMiB={} deviceLocal={} multiInstance={}",
               i, static_cast<double>(heap.size) / (1024.0 * 1024.0),
               (heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0,
               (heap.flags & VK_MEMORY_HEAP_MULTI_INSTANCE_BIT) != 0);
    }

    // VK_EXT_memory_budget is optional and must be queried only when advertised.
    // Its budget/usage values describe driver accounting, not total Android RAM.
    if (hasExtension("VK_EXT_memory_budget")) {
        VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
        budget.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
        VkPhysicalDeviceMemoryProperties2 memory2{};
        memory2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
        memory2.pNext = &budget;
        vkGetPhysicalDeviceMemoryProperties2(physical, &memory2);
        for (uint32_t i = 0; i < memory2.memoryProperties.memoryHeapCount; ++i) {
            AXLOGI("Falkana Vulkan heap budget[{}]: budgetMiB={} usageMiB={}",
                   i, static_cast<double>(budget.heapBudget[i]) / (1024.0 * 1024.0),
                   static_cast<double>(budget.heapUsage[i]) / (1024.0 * 1024.0));
        }
    } else {
        AXLOGI("Falkana Vulkan memory budget: VK_EXT_memory_budget absent");
    }

    const std::array<VkFormat, 6> formats = {
        VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16_SFLOAT,
        VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R16_SFLOAT,
        VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT
    };
    for (const VkFormat format : formats) {
        VkFormatProperties formatProperties{};
        vkGetPhysicalDeviceFormatProperties(physical, format, &formatProperties);
        const auto flags = formatProperties.optimalTilingFeatures;
        AXLOGI("Falkana Vulkan format {}: sampled={} colorAttachment={} depthStencil={} storage={} transferSrc={} transferDst={}",
               static_cast<int>(format),
               (flags & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0,
               (flags & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) != 0,
               (flags & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0,
               (flags & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) != 0,
               (flags & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT) != 0,
               (flags & VK_FORMAT_FEATURE_TRANSFER_DST_BIT) != 0);
    }
#else
    AXLOGW("Falkana Vulkan capability probe was compiled without AX_ENABLE_VK");
#endif
}

} // namespace falkana::engine
