#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#define TAG "FalkanaVkProbe"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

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
    for (const auto& e : out) LOGI("Device extension: %s", e.extensionName);
    return out;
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
        LOGI("GPU[%u] limits: maxImage2D=%u maxBuffer=%llu maxVertexAttribs=%u maxColorAttachments=%u",
             i, props.limits.maxImageDimension2D,
             static_cast<unsigned long long>(props.limits.maxStorageBufferRange),
             props.limits.maxVertexInputAttributes, props.limits.maxColorAttachments);

        if (props.apiVersion >= VK_API_VERSION_1_1) {
            VkPhysicalDeviceFeatures2 features2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
            vkGetPhysicalDeviceFeatures2(devices[i], &features2);
            LOGI("GPU[%u] features: geometryShader=%u tessellationShader=%u samplerAnisotropy=%u",
                 i, features2.features.geometryShader, features2.features.tessellationShader,
                 features2.features.samplerAnisotropy);
        } else {
            LOGW("GPU[%u] reports Vulkan < 1.1; Features2 core query skipped", i);
        }

        uint32_t qCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &qCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(qCount);
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &qCount, queues.data());
        for (uint32_t q = 0; q < qCount; ++q) {
            LOGI("GPU[%u] queue[%u]: flags=0x%x count=%u timestampBits=%u",
                 i, q, queues[q].queueFlags, queues[q].queueCount,
                 queues[q].timestampValidBits);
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
                        uint32_t imageTotal = 0;
                        r = vkGetSwapchainImagesKHR(device, swapchain, &imageTotal, nullptr);
                        logResult("vkGetSwapchainImagesKHR(count)", r);
                        LOGI("Swapchain ready: %s extent=%ux%u images=%u graphicsQ=%u presentQ=%u",
                             props.deviceName, extent.width, extent.height, imageTotal, graphics, present);
                        vkDestroySwapchainKHR(device, swapchain, nullptr);
                        success = (r == VK_SUCCESS && imageTotal > 0);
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
    activity->callbacks->onNativeWindowCreated = onWindowCreated;
    activity->callbacks->onNativeWindowDestroyed = onWindowDestroyed;
    LOGI("Activity created; waiting for native window");
}
