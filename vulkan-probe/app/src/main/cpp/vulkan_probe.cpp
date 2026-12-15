#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>

#define TAG "FalkanaVkProbe"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

static FILE* gReport = nullptr;

static void reportLine(const char* label, const char* value, int code) {
    if (!gReport) return;
    std::fprintf(gReport, "%s: %s (%d)\n", label, value, code);
    std::fflush(gReport);
}

static const char* resultName(VkResult r) {
    switch (r) {
    case VK_SUCCESS: return "VK_SUCCESS";
    case VK_NOT_READY: return "VK_NOT_READY";
    case VK_TIMEOUT: return "VK_TIMEOUT";
    case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
    case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
    case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
    case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
    case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
    case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
    case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
    case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
    default: return "VkResult(see numeric value)";
    }
}

static void logResult(const char* label, VkResult r) {
    reportLine(label, resultName(r), static_cast<int>(r));
    if (r == VK_SUCCESS) LOGI("%s: %s (%d)", label, resultName(r), r);
    else LOGE("%s: %s (%d)", label, resultName(r), r);
}

static bool hasName(const std::vector<VkExtensionProperties>& list, const char* name) {
    return std::any_of(list.begin(), list.end(), [name](const auto& p) {
        return std::strcmp(p.extensionName, name) == 0;
    });
}

static std::vector<VkExtensionProperties> instanceExtensions() {
    uint32_t count = 0;
    VkResult r = vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    logResult("vkEnumerateInstanceExtensionProperties(count)", r);
    if (r != VK_SUCCESS || count == 0) return {};
    std::vector<VkExtensionProperties> out(count);
    r = vkEnumerateInstanceExtensionProperties(nullptr, &count, out.data());
    logResult("vkEnumerateInstanceExtensionProperties(list)", r);
    if (r != VK_SUCCESS) return {};
    out.resize(count);
    for (const auto& e : out) LOGI("Instance extension: %s", e.extensionName);
    return out;
}

static std::vector<VkExtensionProperties> deviceExtensions(VkPhysicalDevice gpu) {
    uint32_t count = 0;
    VkResult r = vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, nullptr);
    logResult("vkEnumerateDeviceExtensionProperties(count)", r);
    if (r != VK_SUCCESS || count == 0) return {};
    std::vector<VkExtensionProperties> out(count);
    r = vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, out.data());
    logResult("vkEnumerateDeviceExtensionProperties(list)", r);
    if (r != VK_SUCCESS) return {};
    out.resize(count);
    for (const auto& e : out) {
        LOGI("Device extension: %s", e.extensionName);
        reportLine("Device extension", e.extensionName, 1);
    }
    return out;
}


static void logMemoryAndFormatCapabilities(VkPhysicalDevice gpu, uint32_t gpuIndex) {
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(gpu, &memory);
    LOGI("GPU[%u] memory: heaps=%u types=%u", gpuIndex, memory.memoryHeapCount, memory.memoryTypeCount);
    for (uint32_t h = 0; h < memory.memoryHeapCount; ++h) {
        const auto& heap = memory.memoryHeaps[h];
        LOGI("GPU[%u] heap[%u]: size=%llu flags=0x%x", gpuIndex, h,
             static_cast<unsigned long long>(heap.size), heap.flags);
        char label[64];
        std::snprintf(label, sizeof(label), "GPU[%u] memory heap[%u] bytes", gpuIndex, h);
        reportLine(label, "available", static_cast<int>(std::min<uint64_t>(heap.size, 0x7fffffff)));
    }
    for (uint32_t t = 0; t < memory.memoryTypeCount; ++t) {
        const auto& type = memory.memoryTypes[t];
        LOGI("GPU[%u] memoryType[%u]: heap=%u propertyFlags=0x%x",
             gpuIndex, t, type.heapIndex, type.propertyFlags);
    }

    struct FormatCheck { VkFormat format; const char* name; VkImageUsageFlags usage; };
    const FormatCheck checks[] = {
        {VK_FORMAT_R32_SFLOAT, "R32_SFLOAT sampled+storage", VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT},
        {VK_FORMAT_R16_SFLOAT, "R16_SFLOAT sampled+storage", VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT},
        {VK_FORMAT_R16G16_SFLOAT, "R16G16_SFLOAT sampled+storage", VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT},
        {VK_FORMAT_R8_UNORM, "R8_UNORM sampled+storage", VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT},
        {VK_FORMAT_R8G8B8A8_UNORM, "RGBA8 sampled+storage", VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT},
        {VK_FORMAT_R16G16B16A16_SFLOAT, "RGBA16F sampled+storage", VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT},
        {VK_FORMAT_R8G8B8A8_UNORM, "RGBA8 color attachment", VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT},
        {VK_FORMAT_R16G16B16A16_SFLOAT, "RGBA16F color attachment", VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT},
        {VK_FORMAT_D32_SFLOAT, "D32_SFLOAT depth attachment", VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT},
        {VK_FORMAT_D24_UNORM_S8_UINT, "D24S8 depth attachment", VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT}
    };
    for (const auto& check : checks) {
        VkImageFormatProperties imageProps{};
        VkResult r = vkGetPhysicalDeviceImageFormatProperties(
            gpu, check.format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
            check.usage, 0, &imageProps);
        const bool supported = r == VK_SUCCESS;
        LOGI("GPU[%u] format %s: %s result=%d maxExtent=%ux%u maxMip=%u sampleCounts=0x%x",
             gpuIndex, check.name, supported ? "SUPPORTED" : "UNSUPPORTED", r,
             supported ? imageProps.maxExtent.width : 0,
             supported ? imageProps.maxExtent.height : 0,
             supported ? imageProps.maxMipLevels : 0,
             supported ? imageProps.sampleCounts : 0);
        reportLine(check.name, supported ? "SUPPORTED" : resultName(r), static_cast<int>(r));
    }
}

static void logPhysicalDevices(VkInstance instance) {
    uint32_t count = 0;
    VkResult r = vkEnumeratePhysicalDevices(instance, &count, nullptr);
    logResult("vkEnumeratePhysicalDevices(count)", r);
    if (r != VK_SUCCESS || count == 0) {
        LOGE("No Vulkan physical devices returned (count=%u)", count);
        return;
    }
    std::vector<VkPhysicalDevice> devices(count);
    r = vkEnumeratePhysicalDevices(instance, &count, devices.data());
    logResult("vkEnumeratePhysicalDevices(list)", r);
    if (r != VK_SUCCESS) return;

    for (uint32_t i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(devices[i], &props);
        LOGI("GPU[%u]: %s vendor=0x%04x device=0x%04x type=%u api=%u.%u.%u driver=%u",
             i, props.deviceName, props.vendorID, props.deviceID, props.deviceType,
             VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion),
             VK_VERSION_PATCH(props.apiVersion), props.driverVersion);
        LOGI("GPU[%u] limits: maxImage2D=%u maxStorageBufferRange=%llu maxVertexAttribs=%u maxColorAttachments=%u maxComputeWorkGroupInvocations=%u maxPushConstants=%u nonCoherentAtomSize=%llu bufferImageGranularity=%llu",
             i, props.limits.maxImageDimension2D,
             static_cast<unsigned long long>(props.limits.maxStorageBufferRange),
             props.limits.maxVertexInputAttributes, props.limits.maxColorAttachments,
             props.limits.maxComputeWorkGroupInvocations, props.limits.maxPushConstantsSize,
             static_cast<unsigned long long>(props.limits.nonCoherentAtomSize),
             static_cast<unsigned long long>(props.limits.bufferImageGranularity));
        logMemoryAndFormatCapabilities(devices[i], i);

        // Use the Vulkan 1.0 feature query for broad Android loader compatibility.
        // Features2 is Vulkan 1.1 / extension entry-point territory and must not
        // be linked as a direct symbol on API 26 devices.
        VkPhysicalDeviceFeatures features{};
        vkGetPhysicalDeviceFeatures(devices[i], &features);
        LOGI("GPU[%u] features: geometryShader=%u tessellationShader=%u samplerAnisotropy=%u fragmentStoresAndAtomics=%u shaderStorageImageExtendedFormats=%u shaderInt16=%u shaderInt64=%u",
             i, features.geometryShader, features.tessellationShader,
             features.samplerAnisotropy, features.fragmentStoresAndAtomics,
             features.shaderStorageImageExtendedFormats, features.shaderInt16, features.shaderInt64);

        uint32_t qCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &qCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(qCount);
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &qCount, queues.data());
        for (uint32_t q = 0; q < qCount; ++q) {
            LOGI("GPU[%u] queue[%u]: flags=0x%x count=%u timestampBits=%u",
                 i, q, queues[q].queueFlags, queues[q].queueCount,
                 queues[q].timestampValidBits);
            char queueLabel[64];
            std::snprintf(queueLabel, sizeof(queueLabel), "GPU[%u] queue[%u] flags", i, q);
            reportLine(queueLabel, "queue family", static_cast<int>(queues[q].queueFlags));
        }
        deviceExtensions(devices[i]);

        // Baseline device creation: no optional features and no device extensions.
        uint32_t graphicsQueue = UINT32_MAX;
        for (uint32_t q = 0; q < qCount; ++q) {
            if (queues[q].queueCount && (queues[q].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                graphicsQueue = q;
                break;
            }
        }
        if (graphicsQueue == UINT32_MAX) {
            LOGW("GPU[%u] has no graphics queue; baseline VkDevice skipped", i);
            continue;
        }
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qInfo.queueFamilyIndex = graphicsQueue;
        qInfo.queueCount = 1;
        qInfo.pQueuePriorities = &priority;
        VkPhysicalDeviceFeatures noFeatures{};
        VkDeviceCreateInfo dInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        dInfo.queueCreateInfoCount = 1;
        dInfo.pQueueCreateInfos = &qInfo;
        dInfo.pEnabledFeatures = &noFeatures;
        VkDevice device = VK_NULL_HANDLE;
        r = vkCreateDevice(devices[i], &dInfo, nullptr, &device);
        logResult("vkCreateDevice(baseline, no extensions)", r);
        if (r == VK_SUCCESS) {
            VkQueue queue = VK_NULL_HANDLE;
            vkGetDeviceQueue(device, graphicsQueue, 0, &queue);
            LOGI("Baseline device created: graphicsQueue=%u queue=%p", graphicsQueue,
                 reinterpret_cast<void*>(queue));
            vkDestroyDevice(device, nullptr);
        }
    }
}


static bool renderAndPresentClearFrame(VkPhysicalDevice gpu, VkDevice device,
                                       VkSurfaceKHR surface, VkSwapchainKHR swapchain,
                                       VkFormat format, VkExtent2D extent,
                                       uint32_t graphicsFamily, uint32_t presentFamily) {
    VkResult r = VK_SUCCESS;
    VkQueue graphicsQueue = VK_NULL_HANDLE, presentQueue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentFamily, 0, &presentQueue);

    uint32_t imageCount = 0;
    r = vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr);
    logResult("vkGetSwapchainImagesKHR(render count)", r);
    if (r != VK_SUCCESS || imageCount == 0) return false;
    std::vector<VkImage> images(imageCount);
    r = vkGetSwapchainImagesKHR(device, swapchain, &imageCount, images.data());
    logResult("vkGetSwapchainImagesKHR(render list)", r);
    if (r != VK_SUCCESS) return false;
    images.resize(imageCount);

    std::vector<VkImageView> views(imageCount, VK_NULL_HANDLE);
    std::vector<VkFramebuffer> framebuffers(imageCount, VK_NULL_HANDLE);
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VkSemaphore acquired = VK_NULL_HANDLE, rendered = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    bool success = false;

    auto cleanup = [&]() {
        vkDeviceWaitIdle(device);
        if (fence) vkDestroyFence(device, fence, nullptr);
        if (rendered) vkDestroySemaphore(device, rendered, nullptr);
        if (acquired) vkDestroySemaphore(device, acquired, nullptr);
        if (commandPool) vkDestroyCommandPool(device, commandPool, nullptr);
        for (auto fb : framebuffers) if (fb) vkDestroyFramebuffer(device, fb, nullptr);
        if (renderPass) vkDestroyRenderPass(device, renderPass, nullptr);
        for (auto view : views) if (view) vkDestroyImageView(device, view, nullptr);
    };

    for (uint32_t i = 0; i < imageCount; ++i) {
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = images[i];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                         VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
        vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        vi.subresourceRange.baseMipLevel = 0;
        vi.subresourceRange.levelCount = 1;
        vi.subresourceRange.baseArrayLayer = 0;
        vi.subresourceRange.layerCount = 1;
        r = vkCreateImageView(device, &vi, nullptr, &views[i]);
        logResult("vkCreateImageView", r);
        if (r != VK_SUCCESS) { cleanup(); return false; }
    }

    VkAttachmentDescription attachment{};
    attachment.format = format;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    rp.attachmentCount = 1;
    rp.pAttachments = &attachment;
    rp.subpassCount = 1;
    rp.pSubpasses = &subpass;
    r = vkCreateRenderPass(device, &rp, nullptr, &renderPass);
    logResult("vkCreateRenderPass(clear)", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    for (uint32_t i = 0; i < imageCount; ++i) {
        VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fi.renderPass = renderPass;
        fi.attachmentCount = 1;
        fi.pAttachments = &views[i];
        fi.width = extent.width;
        fi.height = extent.height;
        fi.layers = 1;
        r = vkCreateFramebuffer(device, &fi, nullptr, &framebuffers[i]);
        logResult("vkCreateFramebuffer", r);
        if (r != VK_SUCCESS) { cleanup(); return false; }
    }

    VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pi.queueFamilyIndex = graphicsFamily;
    pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    r = vkCreateCommandPool(device, &pi, nullptr, &commandPool);
    logResult("vkCreateCommandPool", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = commandPool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    r = vkAllocateCommandBuffers(device, &ai, &commandBuffer);
    logResult("vkAllocateCommandBuffers", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    r = vkCreateSemaphore(device, &si, nullptr, &acquired);
    logResult("vkCreateSemaphore(acquired)", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }
    r = vkCreateSemaphore(device, &si, nullptr, &rendered);
    logResult("vkCreateSemaphore(rendered)", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }
    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    r = vkCreateFence(device, &fenceInfo, nullptr, &fence);
    logResult("vkCreateFence", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    uint32_t imageIndex = 0;
    r = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, acquired, VK_NULL_HANDLE, &imageIndex);
    logResult("vkAcquireNextImageKHR", r);
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) { cleanup(); return false; }

    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    r = vkBeginCommandBuffer(commandBuffer, &bi);
    logResult("vkBeginCommandBuffer", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    VkClearValue clear{};
    clear.color.float32[0] = 0.035f;
    clear.color.float32[1] = 0.12f;
    clear.color.float32[2] = 0.22f;
    clear.color.float32[3] = 1.0f;
    VkRenderPassBeginInfo rbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    rbi.renderPass = renderPass;
    rbi.framebuffer = framebuffers[imageIndex];
    rbi.renderArea.offset = {0, 0};
    rbi.renderArea.extent = extent;
    rbi.clearValueCount = 1;
    rbi.pClearValues = &clear;
    vkCmdBeginRenderPass(commandBuffer, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdEndRenderPass(commandBuffer);
    r = vkEndCommandBuffer(commandBuffer);
    logResult("vkEndCommandBuffer(clear frame)", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &acquired;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commandBuffer;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &rendered;
    r = vkQueueSubmit(graphicsQueue, 1, &submit, fence);
    logResult("vkQueueSubmit(clear frame)", r);
    if (r != VK_SUCCESS) { cleanup(); return false; }

    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &rendered;
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &imageIndex;
    r = vkQueuePresentKHR(presentQueue, &present);
    logResult("vkQueuePresentKHR(clear frame)", r);
    const bool presentOk = (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR);
    VkResult waitResult = vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
    logResult("vkWaitForFences(frame)", waitResult);
    vkDeviceWaitIdle(device);
    success = presentOk && waitResult == VK_SUCCESS;
    reportLine("Actual clear-frame submit/present", success ? "PASS" : "FAIL", success ? 0 : -1);
    LOGI("Actual clear-frame submit/present: %s", success ? "PASS" : "FAIL");
    cleanup();
    return success;
}

static bool createSurfaceAndSwapchain(ANativeWindow* window) {
    const auto available = instanceExtensions();
    if (!hasName(available, VK_KHR_SURFACE_EXTENSION_NAME) ||
        !hasName(available, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME)) {
        LOGW("Surface test skipped: VK_KHR_surface or VK_KHR_android_surface unavailable");
        return false;
    }

    const char* extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
    };
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "Falkana Vulkan Probe";
    app.applicationVersion = 1;
    app.pEngineName = "Falkana";
    app.engineVersion = 1;
    app.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = 2;
    ci.ppEnabledExtensionNames = extensions;
    VkInstance instance = VK_NULL_HANDLE;
    VkResult r = vkCreateInstance(&ci, nullptr, &instance);
    logResult("vkCreateInstance(surface)", r);
    if (r != VK_SUCCESS) return false;

    VkAndroidSurfaceCreateInfoKHR sci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    sci.window = window;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    r = vkCreateAndroidSurfaceKHR(instance, &sci, nullptr, &surface);
    logResult("vkCreateAndroidSurfaceKHR", r);
    if (r != VK_SUCCESS) {
        vkDestroyInstance(instance, nullptr);
        return false;
    }

    uint32_t gpuCount = 0;
    r = vkEnumeratePhysicalDevices(instance, &gpuCount, nullptr);
    logResult("surface vkEnumeratePhysicalDevices(count)", r);
    if (r != VK_SUCCESS || gpuCount == 0) {
        vkDestroySurfaceKHR(instance, surface, nullptr);
        vkDestroyInstance(instance, nullptr);
        return false;
    }
    std::vector<VkPhysicalDevice> gpus(gpuCount);
    r = vkEnumeratePhysicalDevices(instance, &gpuCount, gpus.data());
    logResult("surface vkEnumeratePhysicalDevices(list)", r);
    if (r != VK_SUCCESS) {
        vkDestroySurfaceKHR(instance, surface, nullptr);
        vkDestroyInstance(instance, nullptr);
        return false;
    }

    bool success = false;
    for (auto gpu : gpus) {
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(gpu, &props);
        uint32_t qCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qCount, nullptr);
        std::vector<VkQueueFamilyProperties> qProps(qCount);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qCount, qProps.data());
        uint32_t graphics = UINT32_MAX, present = UINT32_MAX;
        for (uint32_t q = 0; q < qCount; ++q) {
            VkBool32 supported = VK_FALSE;
            r = vkGetPhysicalDeviceSurfaceSupportKHR(gpu, q, surface, &supported);
            logResult("vkGetPhysicalDeviceSurfaceSupportKHR", r);
            LOGI("Surface support GPU=%s queue=%u supported=%u flags=0x%x",
                 props.deviceName, q, supported, qProps[q].queueFlags);
            if (r == VK_SUCCESS && qProps[q].queueCount &&
                (qProps[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) && graphics == UINT32_MAX)
                graphics = q;
            if (r == VK_SUCCESS && qProps[q].queueCount && supported && present == UINT32_MAX)
                present = q;
        }
        if (graphics == UINT32_MAX || present == UINT32_MAX) {
            LOGW("No graphics+present queue pair for %s", props.deviceName);
            continue;
        }

        const auto devExts = deviceExtensions(gpu);
        if (!hasName(devExts, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
            LOGW("VK_KHR_swapchain unavailable on %s", props.deviceName);
            continue;
        }
        const float priority = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> queueInfos;
        uint32_t uniqueFamilies[2] = {graphics, present};
        for (uint32_t j = 0; j < 2; ++j) {
            if (j == 1 && uniqueFamilies[1] == uniqueFamilies[0]) continue;
            VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
            qi.queueFamilyIndex = uniqueFamilies[j];
            qi.queueCount = 1;
            qi.pQueuePriorities = &priority;
            queueInfos.push_back(qi);
        }
        const char* deviceExt = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
        di.pQueueCreateInfos = queueInfos.data();
        di.enabledExtensionCount = 1;
        di.ppEnabledExtensionNames = &deviceExt;
        VkDevice device = VK_NULL_HANDLE;
        r = vkCreateDevice(gpu, &di, nullptr, &device);
        logResult("vkCreateDevice(surface + VK_KHR_swapchain)", r);
        if (r != VK_SUCCESS) continue;

        VkSurfaceCapabilitiesKHR caps{};
        r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &caps);
        logResult("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", r);
        if (r == VK_SUCCESS) {
            uint32_t formatCount = 0, modeCount = 0;
            r = vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &formatCount, nullptr);
            logResult("vkGetPhysicalDeviceSurfaceFormatsKHR(count)", r);
            r = vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &modeCount, nullptr);
            logResult("vkGetPhysicalDeviceSurfacePresentModesKHR(count)", r);
            if (r == VK_SUCCESS && formatCount && modeCount) {
                std::vector<VkSurfaceFormatKHR> formats(formatCount);
                std::vector<VkPresentModeKHR> modes(modeCount);
                VkResult fr = vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &formatCount, formats.data());
                VkResult mr = vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &modeCount, modes.data());
                logResult("vkGetPhysicalDeviceSurfaceFormatsKHR(list)", fr);
                logResult("vkGetPhysicalDeviceSurfacePresentModesKHR(list)", mr);
                if (fr == VK_SUCCESS && mr == VK_SUCCESS && !formats.empty()) {
                    VkSurfaceFormatKHR chosen = formats[0];
                    for (const auto& f : formats) {
                        if (f.format == VK_FORMAT_R8G8B8A8_UNORM ||
                            f.format == VK_FORMAT_R8G8B8A8_SRGB) { chosen = f; break; }
                    }
                    VkExtent2D extent = caps.currentExtent;
                    if (extent.width == UINT32_MAX) {
                        const uint32_t w = static_cast<uint32_t>(ANativeWindow_getWidth(window));
                        const uint32_t h = static_cast<uint32_t>(ANativeWindow_getHeight(window));
                        extent.width = std::clamp(w, caps.minImageExtent.width, caps.maxImageExtent.width);
                        extent.height = std::clamp(h, caps.minImageExtent.height, caps.maxImageExtent.height);
                    }
                    uint32_t imageCount = caps.minImageCount + 1;
                    if (caps.maxImageCount && imageCount > caps.maxImageCount) imageCount = caps.maxImageCount;
                    VkCompositeAlphaFlagBitsKHR alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
                    if (!(caps.supportedCompositeAlpha & alpha)) {
                        for (uint32_t bit = 1; bit; bit <<= 1) {
                            if (caps.supportedCompositeAlpha & bit) { alpha = static_cast<VkCompositeAlphaFlagBitsKHR>(bit); break; }
                        }
                    }
                    if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) {
                        LOGW("Surface does not support COLOR_ATTACHMENT swapchain usage");
                    } else if (extent.width > 0 && extent.height > 0) {
                        VkSwapchainCreateInfoKHR sw{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
                        sw.surface = surface;
                        sw.minImageCount = imageCount;
                        sw.imageFormat = chosen.format;
                        sw.imageColorSpace = chosen.colorSpace;
                        sw.imageExtent = extent;
                        sw.imageArrayLayers = 1;
                        sw.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
                        sw.imageSharingMode = graphics == present ? VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT;
                        sw.queueFamilyIndexCount = graphics == present ? 0 : 2;
                        sw.pQueueFamilyIndices = graphics == present ? nullptr : uniqueFamilies;
                        sw.preTransform = caps.currentTransform;
                        sw.compositeAlpha = alpha;
                        sw.presentMode = VK_PRESENT_MODE_FIFO_KHR;
                        sw.clipped = VK_TRUE;
                        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
                        r = vkCreateSwapchainKHR(device, &sw, nullptr, &swapchain);
                        logResult("vkCreateSwapchainKHR", r);
                        if (r == VK_SUCCESS) {
                            LOGI("Swapchain created: %s extent=%ux%u graphicsQ=%u presentQ=%u",
                                 props.deviceName, extent.width, extent.height, graphics, present);
                            success = renderAndPresentClearFrame(gpu, device, surface, swapchain,
                                                                 chosen.format, extent, graphics, present);
                            vkDestroySwapchainKHR(device, swapchain, nullptr);
                        }
                    }
                }
            }
        }
        vkDestroyDevice(device, nullptr);
        if (success) break;
    }

    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    return success;
}

static void runProbe(ANativeWindow* window) {
    LOGI("========== Falkana Vulkan probe start ==========");
    uint32_t loaderVersion = VK_API_VERSION_1_0;
    auto getVersion = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
        vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));
    if (getVersion) {
        VkResult r = getVersion(&loaderVersion);
        logResult("vkEnumerateInstanceVersion", r);
    } else {
        LOGW("vkEnumerateInstanceVersion unavailable; treating loader as Vulkan 1.0");
    }
    LOGI("Loader API version: %u.%u.%u", VK_VERSION_MAJOR(loaderVersion),
         VK_VERSION_MINOR(loaderVersion), VK_VERSION_PATCH(loaderVersion));
    instanceExtensions();

    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "Falkana Vulkan Probe";
    app.applicationVersion = 1;
    app.pEngineName = "Falkana";
    app.engineVersion = 1;
    app.apiVersion = std::min(loaderVersion, VK_API_VERSION_1_1);
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    VkResult r = vkCreateInstance(&ci, nullptr, &instance);
    logResult("vkCreateInstance(no extensions)", r);
    if (r == VK_SUCCESS) {
        logPhysicalDevices(instance);
        vkDestroyInstance(instance, nullptr);
    }
    const bool surfaceOk = window && createSurfaceAndSwapchain(window);
    reportLine("Surface/swapchain probe", surfaceOk ? "PASS" : "FAIL_OR_UNAVAILABLE", surfaceOk ? 0 : -1);
    LOGI("Surface/swapchain probe: %s", surfaceOk ? "PASS" : "FAIL_OR_UNAVAILABLE");
    LOGI("========== Falkana Vulkan probe end ==========");
}

static void onWindowCreated(ANativeActivity*, ANativeWindow* window) {
    runProbe(window);
}

static void onWindowDestroyed(ANativeActivity*, ANativeWindow*) {
    LOGI("Native window destroyed");
}

extern "C" void ANativeActivity_onCreate(ANativeActivity* activity, void*, size_t) {
    if (activity->externalDataPath) {
        const std::string path = std::string(activity->externalDataPath) + "/falkana-vulkan-report.txt";
        gReport = std::fopen(path.c_str(), "w");
        if (gReport) {
            std::fprintf(gReport, "Falkana Vulkan Probe diagnostic report\n");
            std::fflush(gReport);
            LOGI("Diagnostic report file: %s", path.c_str());
        } else {
            LOGE("Could not open diagnostic report at: %s", path.c_str());
        }
    } else {
        LOGW("App externalDataPath unavailable; report file disabled");
    }
    activity->callbacks->onNativeWindowCreated = onWindowCreated;
    activity->callbacks->onNativeWindowDestroyed = onWindowDestroyed;
    LOGI("Activity created; waiting for native window");
    if (gReport) {
        std::fprintf(gReport, "Activity created; waiting for native window\n");
        std::fflush(gReport);
    }
}
