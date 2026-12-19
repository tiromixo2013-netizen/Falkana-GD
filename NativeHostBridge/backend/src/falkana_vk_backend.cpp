#define VK_USE_PLATFORM_ANDROID_KHR 1
#include "falkana_vk_bridge_api.h"
#include <vulkan/vulkan.h>
#include <android/native_window.h>
#include <android/log.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>
#include <unordered_map>
#include <limits>
#include <utility>
// Native Vulkan stencil pipeline defaults are explicit Vulkan enum values.

namespace {
FalkanaVkDiagnosticsV1 gDiag{FALKANA_VK_BRIDGE_ABI_V1,sizeof(FalkanaVkDiagnosticsV1),0,0,{},{},{},{}};
std::mutex gMutex;
VkInstance gInstance=VK_NULL_HANDLE;
VkPhysicalDevice gPhysical=VK_NULL_HANDLE;
VkDevice gDevice=VK_NULL_HANDLE;
VkQueue gQueue=VK_NULL_HANDLE;
std::uint32_t gQueueFamily=UINT32_MAX;
std::vector<std::uint32_t> gGraphicsQueueFamilies;
VkSurfaceKHR gSurface=VK_NULL_HANDLE;
VkSwapchainKHR gSwapchain=VK_NULL_HANDLE;
VkFormat gFormat=VK_FORMAT_UNDEFINED;
VkExtent2D gExtent{};
std::vector<VkImage> gImages;
std::vector<VkImageView> gViews;
VkCommandPool gCommandPool=VK_NULL_HANDLE;
std::vector<VkCommandBuffer> gCommands;
VkSemaphore gAcquire=VK_NULL_HANDLE;
std::vector<VkSemaphore> gCompletePerImage;
VkFence gFence=VK_NULL_HANDLE;
// Reused mapped vertex upload buffer. The single in-flight frame fence is waited
// before each write, so this allocation is never modified while the GPU reads it.
VkBuffer gSpriteVertexBuffer = VK_NULL_HANDLE;
VkDeviceMemory gSpriteVertexMemory = VK_NULL_HANDLE;
void* gSpriteVertexMapped = nullptr;
VkDeviceSize gSpriteVertexCapacity = 0;
VkBuffer gSpriteIndexBuffer = VK_NULL_HANDLE;
VkDeviceMemory gSpriteIndexMemory = VK_NULL_HANDLE;
void* gSpriteIndexMapped = nullptr;
VkDeviceSize gSpriteIndexCapacity = 0;
VkShaderModule gSpriteVertexShader=VK_NULL_HANDLE;
VkShaderModule gSpriteFragmentShader=VK_NULL_HANDLE;
VkRenderPass gSpriteRenderPass=VK_NULL_HANDLE;
VkRenderPass gSpriteTextureRenderPass=VK_NULL_HANDLE;
std::vector<VkFramebuffer> gSpriteFramebuffers;
struct SpriteStencilAttachment {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
};
std::vector<SpriteStencilAttachment> gSpriteStencilAttachments;
VkFormat gSpriteStencilFormat = VK_FORMAT_UNDEFINED;
VkDescriptorSetLayout gSpriteDescriptorLayout=VK_NULL_HANDLE;
VkDescriptorPool gSpriteDescriptorPool=VK_NULL_HANDLE;
std::vector<VkDescriptorPool> gSpriteDescriptorPools;
VkPipelineLayout gSpritePipelineLayout=VK_NULL_HANDLE;
VkPipeline gSpritePipeline=VK_NULL_HANDLE;
std::unordered_map<std::uint64_t, VkPipeline> gSpritePipelines;
struct CustomShaderModules { VkShaderModule vertex=VK_NULL_HANDLE; VkShaderModule fragment=VK_NULL_HANDLE; };
std::unordered_map<std::uint64_t, CustomShaderModules> gCustomShaderModules;
std::unordered_map<std::uint64_t, std::unordered_map<std::uint64_t, VkPipeline>> gCustomSpritePipelines;
bool gSwapchainColorAttachment=false;
struct SpriteGpuVertex { float x, y, u, v; std::uint8_t r, g, b, a; };
ANativeWindow* gWindow=nullptr;
bool gPaused=false;

struct TextureResource {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    VkDescriptorSet descriptor = VK_NULL_HANDLE;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};
std::unordered_map<std::uint64_t, TextureResource> gTextures;
struct VulkanRenderTarget { VkFramebuffer framebuffer=VK_NULL_HANDLE; SpriteStencilAttachment stencil{}; std::uint32_t width=0, height=0; };
std::unordered_map<std::uint64_t, VulkanRenderTarget> gRenderTargets;

void error(const char* where, VkResult r);

std::uint32_t findMemoryType(std::uint32_t typeBits, VkMemoryPropertyFlags required) {
    VkPhysicalDeviceMemoryProperties props{};
    vkGetPhysicalDeviceMemoryProperties(gPhysical, &props);
    for (std::uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((typeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & required) == required) return i;
    }
    return UINT32_MAX;
}

void destroySpriteVertexBuffer() {
    if (!gDevice) {
        gSpriteVertexBuffer = VK_NULL_HANDLE;
        gSpriteVertexMemory = VK_NULL_HANDLE;
        gSpriteVertexMapped = nullptr;
        gSpriteVertexCapacity = 0;
        return;
    }
    if (gSpriteVertexMapped && gSpriteVertexMemory)
        vkUnmapMemory(gDevice, gSpriteVertexMemory);
    if (gSpriteVertexBuffer)
        vkDestroyBuffer(gDevice, gSpriteVertexBuffer, nullptr);
    if (gSpriteVertexMemory)
        vkFreeMemory(gDevice, gSpriteVertexMemory, nullptr);
    gSpriteVertexBuffer = VK_NULL_HANDLE;
    gSpriteVertexMemory = VK_NULL_HANDLE;
    gSpriteVertexMapped = nullptr;
    gSpriteVertexCapacity = 0;
}

bool ensureSpriteVertexBuffer(VkDeviceSize requiredBytes) {
    if (!gDevice || requiredBytes == 0) return false;
    if (gSpriteVertexBuffer && gSpriteVertexMapped &&
        gSpriteVertexCapacity >= requiredBytes) return true;

    VkDeviceSize capacity = gSpriteVertexCapacity ? gSpriteVertexCapacity : 4096;
    while (capacity < requiredBytes) {
        if (capacity > std::numeric_limits<VkDeviceSize>::max() / 2u) {
            capacity = requiredBytes;
            break;
        }
        capacity *= 2u;
    }

    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
    auto cleanup = [&]() {
        if (mapped && memory) vkUnmapMemory(gDevice, memory);
        if (buffer) vkDestroyBuffer(gDevice, buffer, nullptr);
        if (memory) vkFreeMemory(gDevice, memory, nullptr);
    };

    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = capacity;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VkResult result = vkCreateBuffer(gDevice, &bufferInfo, nullptr, &buffer);
    if (result != VK_SUCCESS) {
        error("vkCreateBuffer(reusable sprite vertices)", result);
        cleanup();
        return false;
    }

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(gDevice, buffer, &requirements);
    const auto hostType = findMemoryType(requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (hostType == UINT32_MAX) {
        error("reusable sprite vertex buffer has no coherent host memory",
              VK_ERROR_FEATURE_NOT_PRESENT);
        cleanup();
        return false;
    }

    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = hostType;
    result = vkAllocateMemory(gDevice, &allocation, nullptr, &memory);
    if (result != VK_SUCCESS) {
        error("vkAllocateMemory(reusable sprite vertices)", result);
        cleanup();
        return false;
    }
    result = vkBindBufferMemory(gDevice, buffer, memory, 0);
    if (result != VK_SUCCESS) {
        error("vkBindBufferMemory(reusable sprite vertices)", result);
        cleanup();
        return false;
    }
    result = vkMapMemory(gDevice, memory, 0, VK_WHOLE_SIZE, 0, &mapped);
    if (result != VK_SUCCESS) {
        error("vkMapMemory(reusable sprite vertices)", result);
        cleanup();
        return false;
    }

    // The caller has already waited for gFence, so the previous allocation is
    // no longer referenced by an executing command buffer.
    destroySpriteVertexBuffer();
    gSpriteVertexBuffer = buffer;
    gSpriteVertexMemory = memory;
    gSpriteVertexMapped = mapped;
    gSpriteVertexCapacity = capacity;
    return true;
}

void destroySpriteIndexBuffer() {
    if (!gDevice) {
        gSpriteIndexBuffer = VK_NULL_HANDLE;
        gSpriteIndexMemory = VK_NULL_HANDLE;
        gSpriteIndexMapped = nullptr;
        gSpriteIndexCapacity = 0;
        return;
    }
    if (gSpriteIndexMapped && gSpriteIndexMemory)
        vkUnmapMemory(gDevice, gSpriteIndexMemory);
    if (gSpriteIndexBuffer)
        vkDestroyBuffer(gDevice, gSpriteIndexBuffer, nullptr);
    if (gSpriteIndexMemory)
        vkFreeMemory(gDevice, gSpriteIndexMemory, nullptr);
    gSpriteIndexBuffer = VK_NULL_HANDLE;
    gSpriteIndexMemory = VK_NULL_HANDLE;
    gSpriteIndexMapped = nullptr;
    gSpriteIndexCapacity = 0;
}

bool ensureSpriteIndexBuffer(VkDeviceSize requiredBytes) {
    if (!gDevice || requiredBytes == 0) return false;
    if (gSpriteIndexBuffer && gSpriteIndexMapped && gSpriteIndexCapacity >= requiredBytes)
        return true;
    VkDeviceSize capacity = gSpriteIndexCapacity ? gSpriteIndexCapacity : 4096;
    while (capacity < requiredBytes) {
        if (capacity > std::numeric_limits<VkDeviceSize>::max() / 2u) {
            capacity = requiredBytes;
            break;
        }
        capacity *= 2u;
    }
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
    auto cleanup = [&]() {
        if (mapped && memory) vkUnmapMemory(gDevice, memory);
        if (buffer) vkDestroyBuffer(gDevice, buffer, nullptr);
        if (memory) vkFreeMemory(gDevice, memory, nullptr);
    };
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = capacity;
    info.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VkResult result = vkCreateBuffer(gDevice, &info, nullptr, &buffer);
    if (result != VK_SUCCESS) { error("vkCreateBuffer(reusable sprite indices)", result); cleanup(); return false; }
    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(gDevice, buffer, &requirements);
    const auto type = findMemoryType(requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (type == UINT32_MAX) { error("sprite index buffer has no coherent host memory", VK_ERROR_FEATURE_NOT_PRESENT); cleanup(); return false; }
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = type;
    result = vkAllocateMemory(gDevice, &allocation, nullptr, &memory);
    if (result != VK_SUCCESS) { error("vkAllocateMemory(sprite indices)", result); cleanup(); return false; }
    result = vkBindBufferMemory(gDevice, buffer, memory, 0);
    if (result != VK_SUCCESS) { error("vkBindBufferMemory(sprite indices)", result); cleanup(); return false; }
    result = vkMapMemory(gDevice, memory, 0, VK_WHOLE_SIZE, 0, &mapped);
    if (result != VK_SUCCESS) { error("vkMapMemory(sprite indices)", result); cleanup(); return false; }
    destroySpriteIndexBuffer();
    gSpriteIndexBuffer = buffer;
    gSpriteIndexMemory = memory;
    gSpriteIndexMapped = mapped;
    gSpriteIndexCapacity = capacity;
    return true;
}

void destroyTextures() {
    if (!gDevice) { gTextures.clear(); return; }
    for (auto& item : gTextures) {
        if (item.second.sampler) vkDestroySampler(gDevice, item.second.sampler, nullptr);
        if (item.second.view) vkDestroyImageView(gDevice, item.second.view, nullptr);
        if (item.second.image) vkDestroyImage(gDevice, item.second.image, nullptr);
        if (item.second.memory) vkFreeMemory(gDevice, item.second.memory, nullptr);
    }
    gTextures.clear();
}

bool createSpriteDescriptorPool() {
    if (!gDevice || !gSpriteDescriptorLayout) return false;
    VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2048};
    VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pool.maxSets = 2048;
    pool.poolSizeCount = 1;
    pool.pPoolSizes = &poolSize;
    VkDescriptorPool created = VK_NULL_HANDLE;
    const VkResult result = vkCreateDescriptorPool(gDevice, &pool, nullptr, &created);
    if (result != VK_SUCCESS) {
        error("vkCreateDescriptorPool(texture page)", result);
        return false;
    }
    try {
        gSpriteDescriptorPools.push_back(created);
    } catch (...) {
        vkDestroyDescriptorPool(gDevice, created, nullptr);
        error("tracking sprite descriptor pool", VK_ERROR_OUT_OF_HOST_MEMORY);
        return false;
    }
    gSpriteDescriptorPool = created;
    return true;
}

bool allocateTextureDescriptor(TextureResource& texture) {
    if (!gSpriteDescriptorLayout || !texture.view || !texture.sampler) return false;
    if (gSpriteDescriptorPools.empty() && !createSpriteDescriptorPool()) return false;

    VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    alloc.descriptorSetCount = 1;
    alloc.pSetLayouts = &gSpriteDescriptorLayout;
    VkResult result = VK_ERROR_OUT_OF_POOL_MEMORY;
    for (const auto pool : gSpriteDescriptorPools) {
        alloc.descriptorPool = pool;
        result = vkAllocateDescriptorSets(gDevice, &alloc, &texture.descriptor);
        if (result == VK_SUCCESS) break;
        if (result != VK_ERROR_OUT_OF_POOL_MEMORY && result != VK_ERROR_FRAGMENTED_POOL) {
            error("vkAllocateDescriptorSets(texture)", result);
            return false;
        }
    }
    if (result != VK_SUCCESS) {
        if (!createSpriteDescriptorPool()) return false;
        alloc.descriptorPool = gSpriteDescriptorPool;
        result = vkAllocateDescriptorSets(gDevice, &alloc, &texture.descriptor);
        if (result != VK_SUCCESS) {
            error("vkAllocateDescriptorSets(new texture page)", result);
            return false;
        }
    }
    VkDescriptorImageInfo image{};
    image.sampler = texture.sampler; image.imageView = texture.view;
    image.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.dstSet = texture.descriptor; write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    vkUpdateDescriptorSets(gDevice, 1, &write, 0, nullptr);
    return true;
}

bool uploadRgba8Texture(std::uint64_t generation, std::uint32_t width,
                        std::uint32_t height, const void* pixels, std::size_t byteCount) {
    if (!gDevice || !gCommandPool || !gQueue || !generation || !width || !height || !pixels)
        return false;
    if (width > std::numeric_limits<std::size_t>::max() / 4u / height ||
        byteCount != static_cast<std::size_t>(width) * height * 4u) return false;
    if (gTextures.find(generation) != gTextures.end()) return true;

    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory imageMemory = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    auto cleanup = [&](bool keepImage = false) {
        if (cmd) vkFreeCommandBuffers(gDevice, gCommandPool, 1, &cmd);
        if (staging) vkDestroyBuffer(gDevice, staging, nullptr);
        if (stagingMemory) vkFreeMemory(gDevice, stagingMemory, nullptr);
        if (!keepImage && image) vkDestroyImage(gDevice, image, nullptr);
        if (!keepImage && imageMemory) vkFreeMemory(gDevice, imageMemory, nullptr);
    };

    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = byteCount;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(gDevice, &bufferInfo, nullptr, &staging) != VK_SUCCESS) { cleanup(); return false; }
    VkMemoryRequirements bufferReq{};
    vkGetBufferMemoryRequirements(gDevice, staging, &bufferReq);
    auto hostType = findMemoryType(bufferReq.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (hostType == UINT32_MAX) { cleanup(); return false; }
    VkMemoryAllocateInfo bufferAlloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    bufferAlloc.allocationSize = bufferReq.size;
    bufferAlloc.memoryTypeIndex = hostType;
    if (vkAllocateMemory(gDevice, &bufferAlloc, nullptr, &stagingMemory) != VK_SUCCESS ||
        vkBindBufferMemory(gDevice, staging, stagingMemory, 0) != VK_SUCCESS) { cleanup(); return false; }
    void* mapped = nullptr;
    if (vkMapMemory(gDevice, stagingMemory, 0, byteCount, 0, &mapped) != VK_SUCCESS) { cleanup(); return false; }
    std::memcpy(mapped, pixels, byteCount);
    vkUnmapMemory(gDevice, stagingMemory);

    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    imageInfo.extent = {width, height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(gDevice, &imageInfo, nullptr, &image) != VK_SUCCESS) { cleanup(); return false; }
    VkMemoryRequirements imageReq{};
    vkGetImageMemoryRequirements(gDevice, image, &imageReq);
    auto deviceType = findMemoryType(imageReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (deviceType == UINT32_MAX) { cleanup(); return false; }
    VkMemoryAllocateInfo imageAlloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    imageAlloc.allocationSize = imageReq.size;
    imageAlloc.memoryTypeIndex = deviceType;
    if (vkAllocateMemory(gDevice, &imageAlloc, nullptr, &imageMemory) != VK_SUCCESS ||
        vkBindImageMemory(gDevice, image, imageMemory, 0) != VK_SUCCESS) { cleanup(); return false; }

    VkCommandBufferAllocateInfo commandAlloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    commandAlloc.commandPool = gCommandPool;
    commandAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    commandAlloc.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(gDevice, &commandAlloc, &cmd) != VK_SUCCESS) { cleanup(); return false; }
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(cmd, &begin) != VK_SUCCESS) { cleanup(); return false; }
    VkImageMemoryBarrier toTransfer{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    toTransfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toTransfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.image = image;
    toTransfer.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
        0, 0, nullptr, 0, nullptr, 1, &toTransfer);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {width, height, 1};
    vkCmdCopyBufferToImage(cmd, staging, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    VkImageMemoryBarrier toShader = toTransfer;
    toShader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toShader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    toShader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toShader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0, 0, nullptr, 0, nullptr, 1, &toShader);
    if (vkEndCommandBuffer(cmd) != VK_SUCCESS) { cleanup(); return false; }
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    if (vkQueueSubmit(gQueue, 1, &submit, VK_NULL_HANDLE) != VK_SUCCESS ||
        vkQueueWaitIdle(gQueue) != VK_SUCCESS) { cleanup(); return false; }

    cleanup(true);

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(gDevice, &viewInfo, nullptr, &view) != VK_SUCCESS) {
        vkDestroyImage(gDevice, image, nullptr);
        vkFreeMemory(gDevice, imageMemory, nullptr);
        return false;
    }
    VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.maxLod = 0.f;
    VkSampler sampler = VK_NULL_HANDLE;
    if (vkCreateSampler(gDevice, &samplerInfo, nullptr, &sampler) != VK_SUCCESS) {
        vkDestroyImageView(gDevice, view, nullptr);
        vkDestroyImage(gDevice, image, nullptr);
        vkFreeMemory(gDevice, imageMemory, nullptr);
        return false;
    }
    TextureResource resource{};
    resource.image=image; resource.memory=imageMemory; resource.view=view;
    resource.sampler=sampler; resource.width=width; resource.height=height;
    if (gSpriteDescriptorPool && !allocateTextureDescriptor(resource)) {
        vkDestroySampler(gDevice,sampler,nullptr); vkDestroyImageView(gDevice,view,nullptr);
        vkDestroyImage(gDevice,image,nullptr); vkFreeMemory(gDevice,imageMemory,nullptr);
        return false;
    }
    try { gTextures.emplace(generation, resource); }
    catch (...) {
        vkDestroySampler(gDevice, sampler, nullptr);
        vkDestroyImageView(gDevice, view, nullptr);
        vkDestroyImage(gDevice, image, nullptr);
        vkFreeMemory(gDevice, imageMemory, nullptr);
        return false;
    }
    return true;
}

void error(const char* where, VkResult r) {
    gDiag.flags|=FALKANA_VK_INIT_FAILED;
    std::snprintf(gDiag.last_error,sizeof(gDiag.last_error),"%s VkResult=%d",where,int(r));
}
bool hasExtension(VkPhysicalDevice p,const char* name) {
    std::uint32_t n=0; if(vkEnumerateDeviceExtensionProperties(p,nullptr,&n,nullptr)!=VK_SUCCESS)return false;
    if(!n)return false;
    std::vector<VkExtensionProperties> e(n); if(vkEnumerateDeviceExtensionProperties(p,nullptr,&n,e.data())!=VK_SUCCESS)return false;
    return std::any_of(e.begin(),e.end(),[&](const auto& x){return std::strcmp(x.extensionName,name)==0;});
}
void destroySpriteRenderObjects() {
    if (!gDevice) return;
    for (auto fb : gSpriteFramebuffers) if (fb) vkDestroyFramebuffer(gDevice, fb, nullptr);
    gSpriteFramebuffers.clear();
    for (auto& attachment : gSpriteStencilAttachments) {
        if (attachment.view) vkDestroyImageView(gDevice, attachment.view, nullptr);
        if (attachment.image) vkDestroyImage(gDevice, attachment.image, nullptr);
        if (attachment.memory) vkFreeMemory(gDevice, attachment.memory, nullptr);
    }
    gSpriteStencilAttachments.clear();
    gSpriteStencilFormat = VK_FORMAT_UNDEFINED;
    for (const auto& entry : gSpritePipelines) {
        if (entry.second) vkDestroyPipeline(gDevice, entry.second, nullptr);
    }
    gSpritePipelines.clear();
    for (auto& program : gCustomSpritePipelines) {
        for (auto& variant : program.second)
            if (variant.second) vkDestroyPipeline(gDevice, variant.second, nullptr);
    }
    gCustomSpritePipelines.clear();
    gSpritePipeline = VK_NULL_HANDLE;
    for (auto pool : gSpriteDescriptorPools) {
        if (pool) vkDestroyDescriptorPool(gDevice, pool, nullptr);
    }
    gSpriteDescriptorPools.clear();
    gSpriteDescriptorPool = VK_NULL_HANDLE;
    for (auto& entry : gTextures) entry.second.descriptor = VK_NULL_HANDLE;
    if (gSpritePipelineLayout) vkDestroyPipelineLayout(gDevice, gSpritePipelineLayout, nullptr);
    gSpritePipelineLayout = VK_NULL_HANDLE;
    if (gSpriteDescriptorLayout) vkDestroyDescriptorSetLayout(gDevice, gSpriteDescriptorLayout, nullptr);
    gSpriteDescriptorLayout = VK_NULL_HANDLE;
    for (auto& target : gRenderTargets) {
        if (target.second.framebuffer) vkDestroyFramebuffer(gDevice, target.second.framebuffer, nullptr);
        if (target.second.stencil.view) vkDestroyImageView(gDevice, target.second.stencil.view, nullptr);
        if (target.second.stencil.image) vkDestroyImage(gDevice, target.second.stencil.image, nullptr);
        if (target.second.stencil.memory) vkFreeMemory(gDevice, target.second.stencil.memory, nullptr);
        auto texture = gTextures.find(target.first);
        if (texture != gTextures.end()) {
            if (texture->second.sampler) vkDestroySampler(gDevice, texture->second.sampler, nullptr);
            if (texture->second.view) vkDestroyImageView(gDevice, texture->second.view, nullptr);
            if (texture->second.image) vkDestroyImage(gDevice, texture->second.image, nullptr);
            if (texture->second.memory) vkFreeMemory(gDevice, texture->second.memory, nullptr);
            gTextures.erase(texture);
        }
    }
    gRenderTargets.clear();
    if (gSpriteTextureRenderPass) vkDestroyRenderPass(gDevice, gSpriteTextureRenderPass, nullptr);
    gSpriteTextureRenderPass = VK_NULL_HANDLE;
    if (gSpriteRenderPass) vkDestroyRenderPass(gDevice, gSpriteRenderPass, nullptr);
    gSpriteRenderPass = VK_NULL_HANDLE;
}
void destroySwapchain() {
    if(gDevice) vkDeviceWaitIdle(gDevice);
    destroySpriteRenderObjects();
    for(auto semaphore:gCompletePerImage) if(semaphore) vkDestroySemaphore(gDevice,semaphore,nullptr);
    gCompletePerImage.clear();
    for(auto v:gViews) if(v) vkDestroyImageView(gDevice,v,nullptr);
    gViews.clear(); gImages.clear();
    if(gCommandPool&&!gCommands.empty())vkFreeCommandBuffers(gDevice,gCommandPool,static_cast<std::uint32_t>(gCommands.size()),gCommands.data());
    gCommands.clear();
    if(gSwapchain){vkDestroySwapchainKHR(gDevice,gSwapchain,nullptr);gSwapchain=VK_NULL_HANDLE;}
    if(gSurface && gInstance){vkDestroySurfaceKHR(gInstance,gSurface,nullptr);gSurface=VK_NULL_HANDLE;}
}
void destroyAll() {
    if(gDevice) vkDeviceWaitIdle(gDevice);
    if(gSpriteVertexShader){vkDestroyShaderModule(gDevice,gSpriteVertexShader,nullptr);gSpriteVertexShader=VK_NULL_HANDLE;}
    if(gSpriteFragmentShader){vkDestroyShaderModule(gDevice,gSpriteFragmentShader,nullptr);gSpriteFragmentShader=VK_NULL_HANDLE;}
    // Descriptor sets are owned by the swapchain render objects and refer
    // to texture views. Tear those sets down before destroying their views.
    destroySwapchain();
    for (auto& program : gCustomShaderModules) {
        if (program.second.vertex) vkDestroyShaderModule(gDevice, program.second.vertex, nullptr);
        if (program.second.fragment) vkDestroyShaderModule(gDevice, program.second.fragment, nullptr);
    }
    gCustomShaderModules.clear();
    gCustomSpritePipelines.clear();
    destroySpriteVertexBuffer();
    destroySpriteIndexBuffer();
    destroyTextures();
    if(gCommandPool){vkDestroyCommandPool(gDevice,gCommandPool,nullptr);gCommandPool=VK_NULL_HANDLE;}
    if(gFence)vkDestroyFence(gDevice,gFence,nullptr);
    if(gAcquire)vkDestroySemaphore(gDevice,gAcquire,nullptr);
    gFence=VK_NULL_HANDLE;gAcquire=VK_NULL_HANDLE;
    if(gDevice){vkDeviceWaitIdle(gDevice);vkDestroyDevice(gDevice,nullptr);gDevice=VK_NULL_HANDLE;}
    if(gInstance){vkDestroyInstance(gInstance,nullptr);gInstance=VK_NULL_HANDLE;}
    if(gWindow){ANativeWindow_release(gWindow);gWindow=nullptr;}
}
bool createInstance() {
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName="Falkana GD";app.applicationVersion=1;
    app.pEngineName="Falkana Native Vulkan";app.engineVersion=1;app.apiVersion=VK_API_VERSION_1_1;
    const char* exts[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ci.pApplicationInfo=&app;
    ci.enabledExtensionCount=2;ci.ppEnabledExtensionNames=exts;
    VkResult r=vkCreateInstance(&ci,nullptr,&gInstance);if(r!=VK_SUCCESS){error("vkCreateInstance",r);return false;}
    gDiag.flags|=FALKANA_VK_INSTANCE_READY;std::snprintf(gDiag.api_version,sizeof(gDiag.api_version),"Vulkan 1.1");return true;
}
bool chooseDevice() {
    std::uint32_t n=0;
    VkResult r=vkEnumeratePhysicalDevices(gInstance,&n,nullptr);
    if(r!=VK_SUCCESS||!n){error("vkEnumeratePhysicalDevices",r==VK_SUCCESS?VK_ERROR_INITIALIZATION_FAILED:r);return false;}
    std::vector<VkPhysicalDevice> ds(n);
    r=vkEnumeratePhysicalDevices(gInstance,&n,ds.data());
    if(r!=VK_SUCCESS){error("vkEnumeratePhysicalDevices(list)",r);return false;}

    for(auto p:ds){
        if(!hasExtension(p,VK_KHR_SWAPCHAIN_EXTENSION_NAME))continue;
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(p,&props);
        if(props.apiVersion < VK_API_VERSION_1_1)continue;

        // Framebuffer compression is normally an implementation detail of the
        // mobile GPU/driver (for example UBWC/AFBC). Vulkan does not expose a
        // portable switch to force those schemes. Keep application-owned color
        // images on OPTIMAL tiling and report capabilities without claiming
        // that format support proves compression is active.
        VkFormatProperties rgba8Properties{};
        VkFormatProperties bgra8Properties{};
        vkGetPhysicalDeviceFormatProperties(p, VK_FORMAT_R8G8B8A8_UNORM, &rgba8Properties);
        vkGetPhysicalDeviceFormatProperties(p, VK_FORMAT_B8G8R8A8_UNORM, &bgra8Properties);
        const bool compressionControlAdvertised =
            hasExtension(p, "VK_EXT_image_compression_control");
        std::fprintf(stderr,
            "FALKANA_VK_FRAMEBUFFER_MEMORY_POLICY vendor=0x%04x device=0x%04x type=%u "
            "tiling=OPTIMAL driver_managed_compression=YES explicit_compression_control_ext=%s "
            "rgba8_optimal_features=0x%08x bgra8_optimal_features=0x%08x "
            "note=capability_probe_only_compression_state_not_exposed_portably\\n",
            props.vendorID, props.deviceID, static_cast<unsigned int>(props.deviceType),
            compressionControlAdvertised ? "advertised" : "not_advertised",
            rgba8Properties.optimalTilingFeatures, bgra8Properties.optimalTilingFeatures);

        std::uint32_t qn=0;
        vkGetPhysicalDeviceQueueFamilyProperties(p,&qn,nullptr);
        if(!qn)continue;
        std::vector<VkQueueFamilyProperties> qs(qn);
        vkGetPhysicalDeviceQueueFamilyProperties(p,&qn,qs.data());

        std::vector<std::uint32_t> graphicsFamilies;
        for(std::uint32_t i=0;i<qn;++i){
            if((qs[i].queueFlags&VK_QUEUE_GRAPHICS_BIT) && qs[i].queueCount>0)
                graphicsFamilies.push_back(i);
        }
        if(graphicsFamilies.empty())continue;

        gPhysical=p;
        gGraphicsQueueFamilies=std::move(graphicsFamilies);
        gQueueFamily=gGraphicsQueueFamilies.front();
        std::snprintf(gDiag.physical_device,sizeof(gDiag.physical_device),"%s",props.deviceName);
        return true;
    }
    error("no Vulkan 1.1 physical device with VK_KHR_swapchain and a graphics queue",
          VK_ERROR_FEATURE_NOT_PRESENT);
    return false;
}
bool createDevice() {
    if(gGraphicsQueueFamilies.empty()){
        error("device creation has no enumerated graphics queue families",VK_ERROR_INITIALIZATION_FAILED);
        return false;
    }
    float priority=1.f;
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    queueInfos.reserve(gGraphicsQueueFamilies.size());
    for(const auto family:gGraphicsQueueFamilies){
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex=family;
        qi.queueCount=1;
        qi.pQueuePriorities=&priority;
        queueInfos.push_back(qi);
    }
    const char* exts[]={VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo ci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    ci.queueCreateInfoCount=static_cast<std::uint32_t>(queueInfos.size());
    ci.pQueueCreateInfos=queueInfos.data();
    ci.enabledExtensionCount=1;
    ci.ppEnabledExtensionNames=exts;
    VkResult r=vkCreateDevice(gPhysical,&ci,nullptr,&gDevice);
    if(r!=VK_SUCCESS){error("vkCreateDevice",r);return false;}
    vkGetDeviceQueue(gDevice,gQueueFamily,0,&gQueue);
    VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    if((r=vkCreateSemaphore(gDevice,&si,nullptr,&gAcquire))!=VK_SUCCESS){error("vkCreateSemaphore(acquire)",r);return false;}
    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};fi.flags=VK_FENCE_CREATE_SIGNALED_BIT;
    if((r=vkCreateFence(gDevice,&fi,nullptr,&gFence))!=VK_SUCCESS){error("vkCreateFence",r);return false;}
    VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pi.queueFamilyIndex=gQueueFamily;
    pi.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    if((r=vkCreateCommandPool(gDevice,&pi,nullptr,&gCommandPool))!=VK_SUCCESS){error("vkCreateCommandPool(device)",r);return false;}
    const std::uint8_t solidWhitePixel[4] = {255, 255, 255, 255};
    if (!uploadRgba8Texture(FALKANA_VK_SOLID_WHITE_TEXTURE_GENERATION_V1,
            1, 1, solidWhitePixel, sizeof(solidWhitePixel))) {
        error("upload reserved solid-white texture", VK_ERROR_OUT_OF_HOST_MEMORY);
        return false;
    }
    gDiag.flags|=FALKANA_VK_DEVICE_READY;return true;
}
bool mapCocosBlendFactor(std::uint32_t factor, VkBlendFactor& mapped) {
    switch (factor) {
        case 0x0000u: mapped = VK_BLEND_FACTOR_ZERO; return true; // GL_ZERO
        case 0x0001u: mapped = VK_BLEND_FACTOR_ONE; return true; // GL_ONE
        case 0x0300u: mapped = VK_BLEND_FACTOR_SRC_COLOR; return true;
        case 0x0301u: mapped = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR; return true;
        case 0x0302u: mapped = VK_BLEND_FACTOR_SRC_ALPHA; return true;
        case 0x0303u: mapped = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; return true;
        case 0x0304u: mapped = VK_BLEND_FACTOR_DST_ALPHA; return true;
        case 0x0305u: mapped = VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA; return true;
        case 0x0306u: mapped = VK_BLEND_FACTOR_DST_COLOR; return true;
        case 0x0307u: mapped = VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR; return true;
        case 0x0308u: mapped = VK_BLEND_FACTOR_SRC_ALPHA_SATURATE; return true; // GL_SRC_ALPHA_SATURATE
        default: return false;
    }
}

bool mapCocosStencilOp(std::uint32_t op, VkStencilOp& mapped) {
    switch (op) {
        case 0x0000u: mapped = VK_STENCIL_OP_ZERO; return true; // GL_ZERO
        case 0x1e00u: mapped = VK_STENCIL_OP_KEEP; return true; // GL_KEEP
        case 0x1e01u: mapped = VK_STENCIL_OP_REPLACE; return true;
        case 0x1e02u: mapped = VK_STENCIL_OP_INCREMENT_AND_CLAMP; return true;
        case 0x1e03u: mapped = VK_STENCIL_OP_DECREMENT_AND_CLAMP; return true;
        case 0x150au: mapped = VK_STENCIL_OP_INVERT; return true;
        case 0x8507u: mapped = VK_STENCIL_OP_INCREMENT_AND_WRAP; return true;
        case 0x8508u: mapped = VK_STENCIL_OP_DECREMENT_AND_WRAP; return true;
        default: return false;
    }
}

bool mapCocosStencilCompare(std::uint32_t op, VkCompareOp& mapped) {
    switch (op) {
        case 0x0200u: mapped = VK_COMPARE_OP_NEVER; return true;
        case 0x0201u: mapped = VK_COMPARE_OP_LESS; return true;
        case 0x0202u: mapped = VK_COMPARE_OP_EQUAL; return true;
        case 0x0203u: mapped = VK_COMPARE_OP_LESS_OR_EQUAL; return true;
        case 0x0204u: mapped = VK_COMPARE_OP_GREATER; return true;
        case 0x0205u: mapped = VK_COMPARE_OP_NOT_EQUAL; return true;
        case 0x0206u: mapped = VK_COMPARE_OP_GREATER_OR_EQUAL; return true;
        case 0x0207u: mapped = VK_COMPARE_OP_ALWAYS; return true;
        default: return false;
    }
}

std::uint64_t spriteBlendPipelineKey(VkBlendFactor source, VkBlendFactor destination,
    std::uint32_t stencilMode, VkCompareOp compare, VkStencilOp fail,
    VkStencilOp depthFail, VkStencilOp pass) {
    std::uint64_t key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(source)) << 32u) |
        static_cast<std::uint32_t>(destination);
    const std::uint64_t stencilKey = (static_cast<std::uint64_t>(stencilMode) & 3u) |
        ((static_cast<std::uint64_t>(compare) & 7u) << 2u) |
        ((static_cast<std::uint64_t>(fail) & 7u) << 5u) |
        ((static_cast<std::uint64_t>(depthFail) & 7u) << 8u) |
        ((static_cast<std::uint64_t>(pass) & 7u) << 11u);
    key ^= stencilKey + 0x9e3779b97f4a7c15ull + (key << 6u) + (key >> 2u);
    return key;
}

VkPipeline createSpritePipeline(VkBlendFactor source, VkBlendFactor destination, std::uint32_t stencilMode,
    VkCompareOp compare, VkStencilOp fail, VkStencilOp depthFail, VkStencilOp pass,
    VkShaderModule vertexOverride = VK_NULL_HANDLE, VkShaderModule fragmentOverride = VK_NULL_HANDLE) {
    if (!gDevice || !gSpriteRenderPass || !gSpritePipelineLayout ||
        ! (vertexOverride ? vertexOverride : gSpriteVertexShader) || !(fragmentOverride ? fragmentOverride : gSpriteFragmentShader)) return VK_NULL_HANDLE;
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertexOverride ? vertexOverride : gSpriteVertexShader;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragmentOverride ? fragmentOverride : gSpriteFragmentShader;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{0, sizeof(SpriteGpuVertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0] = {0, 0, VK_FORMAT_R32G32_SFLOAT, static_cast<std::uint32_t>(offsetof(SpriteGpuVertex, x))};
    attrs[1] = {1, 0, VK_FORMAT_R32G32_SFLOAT, static_cast<std::uint32_t>(offsetof(SpriteGpuVertex, u))};
    attrs[2] = {2, 0, VK_FORMAT_R8G8B8A8_UNORM, static_cast<std::uint32_t>(offsetof(SpriteGpuVertex, r))};
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &binding;
    vi.vertexAttributeDescriptionCount = 3;
    vi.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = 1;
    vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState attachment{};
    attachment.blendEnable = VK_TRUE;
    attachment.srcColorBlendFactor = source;
    attachment.dstColorBlendFactor = destination;
    attachment.colorBlendOp = VK_BLEND_OP_ADD;
    attachment.srcAlphaBlendFactor = source;
    attachment.dstAlphaBlendFactor = destination;
    attachment.alphaBlendOp = VK_BLEND_OP_ADD;
    attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (stencilMode == 1u) attachment.colorWriteMask = 0;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1;
    blend.pAttachments = &attachment;

    VkPipelineDepthStencilStateCreateInfo depthStencil{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    if (stencilMode != 0u) {
        depthStencil.stencilTestEnable = VK_TRUE;
        VkStencilOpState stencil{};
        stencil.failOp = fail;
        stencil.passOp = pass;
        stencil.depthFailOp = depthFail;
        stencil.compareOp = compare;
        stencil.compareMask = 0xffu;
        stencil.writeMask = 0xffu;
        stencil.reference = 0u;
        depthStencil.front = stencil;
        depthStencil.back = stencil;
    }
    VkDynamicState dynamicStates[5] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_STENCIL_REFERENCE, VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
        VK_DYNAMIC_STATE_STENCIL_WRITE_MASK};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 5;
    dynamic.pDynamicStates = dynamicStates;

    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &vi;
    info.pInputAssemblyState = &ia;
    info.pViewportState = &vp;
    info.pRasterizationState = &rs;
    info.pMultisampleState = &ms;
    info.pDepthStencilState = &depthStencil;
    info.pColorBlendState = &blend;
    info.pDynamicState = &dynamic;
    info.layout = gSpritePipelineLayout;
    info.renderPass = gSpriteRenderPass;
    info.subpass = 0;

    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(gDevice, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline);
    if (result != VK_SUCCESS) {
        error("vkCreateGraphicsPipelines(sprite blend variant)", result);
        return VK_NULL_HANDLE;
    }
    return pipeline;
}

VkPipeline spritePipelineForBlend(std::uint32_t sourceGl, std::uint32_t destinationGl,
    std::uint32_t stencilMode = 0u, std::uint32_t compareOpGl = 0x0207u,
    std::uint32_t failGl = 0x1e00u, std::uint32_t depthFailGl = 0x1e00u,
    std::uint32_t passGl = 0x1e00u) {
    VkBlendFactor source{}, destination{};
    VkCompareOp compare{};
    VkStencilOp fail{}, depthFail{}, pass{};
    if (!mapCocosBlendFactor(sourceGl, source) ||
        !mapCocosBlendFactor(destinationGl, destination) ||
        !mapCocosStencilCompare(compareOpGl, compare) ||
        !mapCocosStencilOp(failGl, fail) ||
        !mapCocosStencilOp(depthFailGl, depthFail) ||
        !mapCocosStencilOp(passGl, pass)) return VK_NULL_HANDLE;
    if (stencilMode > 2u) return VK_NULL_HANDLE;
    const auto key = spriteBlendPipelineKey(source, destination, stencilMode, compare, fail, depthFail, pass);
    const auto found = gSpritePipelines.find(key);
    if (found != gSpritePipelines.end()) return found->second;
    const auto pipeline = createSpritePipeline(source, destination, stencilMode, compare, fail, depthFail, pass);
    if (!pipeline) return VK_NULL_HANDLE;
    try {
        gSpritePipelines.emplace(key, pipeline);
    } catch (...) {
        vkDestroyPipeline(gDevice, pipeline, nullptr);
        return VK_NULL_HANDLE;
    }
    return pipeline;
}

VkPipeline customSpritePipelineForBlend(std::uint64_t programId, std::uint32_t sourceGl,
    std::uint32_t destinationGl, std::uint32_t stencilMode, std::uint32_t compareOpGl,
    std::uint32_t failGl, std::uint32_t depthFailGl, std::uint32_t passGl) {
    const auto modules = gCustomShaderModules.find(programId);
    if (!programId || modules == gCustomShaderModules.end()) return VK_NULL_HANDLE;
    VkBlendFactor source{}, destination{};
    VkCompareOp compare{};
    VkStencilOp fail{}, depthFail{}, pass{};
    if (!mapCocosBlendFactor(sourceGl, source) || !mapCocosBlendFactor(destinationGl, destination) ||
        !mapCocosStencilCompare(compareOpGl, compare) || !mapCocosStencilOp(failGl, fail) ||
        !mapCocosStencilOp(depthFailGl, depthFail) || !mapCocosStencilOp(passGl, pass) || stencilMode > 2u)
        return VK_NULL_HANDLE;
    const auto stateKey = spriteBlendPipelineKey(source, destination, stencilMode, compare, fail, depthFail, pass);
    auto program = gCustomSpritePipelines.find(programId);
    if (program != gCustomSpritePipelines.end()) {
        const auto found = program->second.find(stateKey);
        if (found != program->second.end()) return found->second;
    }
    const auto pipeline = createSpritePipeline(source, destination, stencilMode, compare, fail, depthFail, pass,
        modules->second.vertex, modules->second.fragment);
    if (!pipeline) return VK_NULL_HANDLE;
    try { gCustomSpritePipelines[programId].emplace(stateKey, pipeline); }
    catch (...) { vkDestroyPipeline(gDevice, pipeline, nullptr); return VK_NULL_HANDLE; }
    std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
        "custom Vulkan sprite pipeline created program=%llu",
        static_cast<unsigned long long>(programId));
    return pipeline;
}

VkFormat chooseSpriteStencilFormat() {
    const VkFormat candidates[] = {
        VK_FORMAT_D24_UNORM_S8_UINT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D16_UNORM_S8_UINT
    };
    for (const auto format : candidates) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(gPhysical, format, &properties);
        if (properties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
            return format;
    }
    return VK_FORMAT_UNDEFINED;
}

bool createSpriteStencilAttachment(SpriteStencilAttachment& out) {
    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = gSpriteStencilFormat;
    imageInfo.extent = {gExtent.width, gExtent.height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkResult result = vkCreateImage(gDevice, &imageInfo, nullptr, &out.image);
    if (result != VK_SUCCESS) { error("vkCreateImage(sprite stencil)", result); return false; }

    VkMemoryRequirements requirements{};
    vkGetImageMemoryRequirements(gDevice, out.image, &requirements);
    const auto memoryType = findMemoryType(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (memoryType == UINT32_MAX) {
        error("no device-local memory type for sprite stencil", VK_ERROR_FEATURE_NOT_PRESENT);
        return false;
    }
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = memoryType;
    result = vkAllocateMemory(gDevice, &allocation, nullptr, &out.memory);
    if (result != VK_SUCCESS) { error("vkAllocateMemory(sprite stencil)", result); return false; }
    result = vkBindImageMemory(gDevice, out.image, out.memory, 0);
    if (result != VK_SUCCESS) { error("vkBindImageMemory(sprite stencil)", result); return false; }

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = out.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = gSpriteStencilFormat;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, 0, 1, 0, 1};
    result = vkCreateImageView(gDevice, &viewInfo, nullptr, &out.view);
    if (result != VK_SUCCESS) { error("vkCreateImageView(sprite stencil)", result); return false; }
    return true;
}

bool createSpriteRenderObjects() {
    if (!gDevice || !gSwapchainColorAttachment || gViews.empty()) return false;
    gSpriteStencilFormat = chooseSpriteStencilFormat();
    if (gSpriteStencilFormat == VK_FORMAT_UNDEFINED) {
        error("no Vulkan depth/stencil attachment format supports stencil", VK_ERROR_FORMAT_NOT_SUPPORTED);
        return false;
    }
    gSpriteStencilAttachments.clear();
    gSpriteStencilAttachments.reserve(gViews.size());
    for (std::size_t i = 0; i < gViews.size(); ++i) {
        SpriteStencilAttachment attachment{};
        if (!createSpriteStencilAttachment(attachment)) {
            if (attachment.view) vkDestroyImageView(gDevice, attachment.view, nullptr);
            if (attachment.image) vkDestroyImage(gDevice, attachment.image, nullptr);
            if (attachment.memory) vkFreeMemory(gDevice, attachment.memory, nullptr);
            return false;
        }
        gSpriteStencilAttachments.push_back(attachment);
    }
    VkAttachmentDescription color{};
    color.format = gFormat; color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentDescription stencil{};
    stencil.format = gSpriteStencilFormat;
    stencil.samples = VK_SAMPLE_COUNT_1_BIT;
    stencil.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    stencil.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    stencil.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    stencil.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    stencil.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    stencil.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentDescription attachments[] = {color, stencil};
    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference stencilRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1; subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &stencilRef;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL; dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    rp.attachmentCount = 2; rp.pAttachments = attachments;
    rp.subpassCount = 1; rp.pSubpasses = &subpass;
    rp.dependencyCount = 1; rp.pDependencies = &dependency;
    VkResult vr = vkCreateRenderPass(gDevice, &rp, nullptr, &gSpriteRenderPass);
    if (vr != VK_SUCCESS) { error("vkCreateRenderPass(sprite)", vr); return false; }
    // Offscreen pass is render-pass compatible with the swapchain pass (same
    // attachment formats/subpass), but leaves its color image shader-readable.
    auto targetColor = color;
    targetColor.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkAttachmentDescription targetAttachments[] = {targetColor, stencil};
    VkRenderPassCreateInfo targetRp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    targetRp.attachmentCount = 2;
    targetRp.pAttachments = targetAttachments;
    targetRp.subpassCount = 1;
    targetRp.pSubpasses = &subpass;
    targetRp.dependencyCount = 1;
    targetRp.pDependencies = &dependency;
    vr = vkCreateRenderPass(gDevice, &targetRp, nullptr, &gSpriteTextureRenderPass);
    if (vr != VK_SUCCESS) { error("vkCreateRenderPass(sprite texture)", vr); return false; }

    for (std::size_t i = 0; i < gViews.size(); ++i) {
        VkImageView framebufferAttachments[] = {gViews[i], gSpriteStencilAttachments[i].view};
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass = gSpriteRenderPass;
        fb.attachmentCount = 2;
        fb.pAttachments = framebufferAttachments;
        fb.width = gExtent.width; fb.height = gExtent.height; fb.layers = 1;
        VkFramebuffer framebuffer = VK_NULL_HANDLE;
        vr = vkCreateFramebuffer(gDevice, &fb, nullptr, &framebuffer);
        if (vr != VK_SUCCESS) { error("vkCreateFramebuffer(sprite)", vr); return false; }
        gSpriteFramebuffers.push_back(framebuffer);
    }
    VkDescriptorSetLayoutBinding textureBinding{};
    textureBinding.binding = 0;
    textureBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    textureBinding.descriptorCount = 1;
    textureBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo ds{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    ds.bindingCount = 1; ds.pBindings = &textureBinding;
    vr = vkCreateDescriptorSetLayout(gDevice, &ds, nullptr, &gSpriteDescriptorLayout);
    if (vr != VK_SUCCESS) { error("vkCreateDescriptorSetLayout(sprite)", vr); return false; }
    if (!createSpriteDescriptorPool()) return false;
    VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pl.setLayoutCount = 1; pl.pSetLayouts = &gSpriteDescriptorLayout;
    vr = vkCreatePipelineLayout(gDevice, &pl, nullptr, &gSpritePipelineLayout);
    if (vr != VK_SUCCESS) { error("vkCreatePipelineLayout(sprite)", vr); return false; }
    for (auto& entry : gTextures) {
        if (!allocateTextureDescriptor(entry.second)) return false;
    }

    if (!gSpriteVertexShader || !gSpriteFragmentShader) return true;
    const auto defaultPipeline = createSpritePipeline(
        VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, 0u, VK_COMPARE_OP_ALWAYS,
        VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP);
    if (!defaultPipeline) return false;
    const auto defaultKey = spriteBlendPipelineKey(
        VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, 0u, VK_COMPARE_OP_ALWAYS,
        VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP);
    try {
        gSpritePipelines.emplace(defaultKey, defaultPipeline);
    } catch (...) {
        vkDestroyPipeline(gDevice, defaultPipeline, nullptr);
        error("tracking default sprite blend pipeline", VK_ERROR_OUT_OF_HOST_MEMORY);
        return false;
    }
    gSpritePipeline = defaultPipeline;
    return true;
}


int createVulkanRenderTarget(std::uint64_t generation, std::uint32_t width, std::uint32_t height) {
    if (!gDevice || !gSpriteTextureRenderPass || !gSpriteDescriptorLayout ||
        !generation || !width || !height || gTextures.count(generation) ||
        gRenderTargets.count(generation)) return 0;
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(gPhysical, &properties);
    if (width > properties.limits.maxImageDimension2D ||
        height > properties.limits.maxImageDimension2D) return 0;
    VkFormatProperties formatProperties{};
    vkGetPhysicalDeviceFormatProperties(gPhysical, gFormat, &formatProperties);
    const auto needed = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    if ((formatProperties.optimalTilingFeatures & needed) != needed) return 0;

    TextureResource texture{};
    VulkanRenderTarget target{};
    target.width = width; target.height = height;
    auto fail = [&]() {
        if (target.framebuffer) vkDestroyFramebuffer(gDevice, target.framebuffer, nullptr);
        if (target.stencil.view) vkDestroyImageView(gDevice, target.stencil.view, nullptr);
        if (target.stencil.image) vkDestroyImage(gDevice, target.stencil.image, nullptr);
        if (target.stencil.memory) vkFreeMemory(gDevice, target.stencil.memory, nullptr);
        if (texture.descriptor) {
            // Descriptor sets are pool-owned and are reclaimed with the pool.
            texture.descriptor = VK_NULL_HANDLE;
        }
        if (texture.sampler) vkDestroySampler(gDevice, texture.sampler, nullptr);
        if (texture.view) vkDestroyImageView(gDevice, texture.view, nullptr);
        if (texture.image) vkDestroyImage(gDevice, texture.image, nullptr);
        if (texture.memory) vkFreeMemory(gDevice, texture.memory, nullptr);
        return 0;
    };

    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = gFormat;
    imageInfo.extent = {width, height, 1};
    imageInfo.mipLevels = 1; imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(gDevice, &imageInfo, nullptr, &texture.image) != VK_SUCCESS) return fail();
    VkMemoryRequirements imageReq{};
    vkGetImageMemoryRequirements(gDevice, texture.image, &imageReq);
    const auto deviceType = findMemoryType(imageReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (deviceType == UINT32_MAX) return fail();
    VkMemoryAllocateInfo imageAlloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    imageAlloc.allocationSize = imageReq.size; imageAlloc.memoryTypeIndex = deviceType;
    if (vkAllocateMemory(gDevice, &imageAlloc, nullptr, &texture.memory) != VK_SUCCESS ||
        vkBindImageMemory(gDevice, texture.image, texture.memory, 0) != VK_SUCCESS) return fail();

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = texture.image; viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = gFormat;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (vkCreateImageView(gDevice, &viewInfo, nullptr, &texture.view) != VK_SUCCESS) return fail();
    VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    samplerInfo.magFilter = VK_FILTER_LINEAR; samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.maxLod = 0.f;
    if (vkCreateSampler(gDevice, &samplerInfo, nullptr, &texture.sampler) != VK_SUCCESS) return fail();

    VkImageCreateInfo stencilInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    stencilInfo.imageType = VK_IMAGE_TYPE_2D; stencilInfo.format = gSpriteStencilFormat;
    stencilInfo.extent = {width, height, 1}; stencilInfo.mipLevels = 1; stencilInfo.arrayLayers = 1;
    stencilInfo.samples = VK_SAMPLE_COUNT_1_BIT; stencilInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    stencilInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    stencilInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    stencilInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(gDevice, &stencilInfo, nullptr, &target.stencil.image) != VK_SUCCESS) return fail();
    VkMemoryRequirements stencilReq{};
    vkGetImageMemoryRequirements(gDevice, target.stencil.image, &stencilReq);
    const auto stencilType = findMemoryType(stencilReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (stencilType == UINT32_MAX) return fail();
    VkMemoryAllocateInfo stencilAlloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    stencilAlloc.allocationSize = stencilReq.size; stencilAlloc.memoryTypeIndex = stencilType;
    if (vkAllocateMemory(gDevice, &stencilAlloc, nullptr, &target.stencil.memory) != VK_SUCCESS ||
        vkBindImageMemory(gDevice, target.stencil.image, target.stencil.memory, 0) != VK_SUCCESS) return fail();
    VkImageViewCreateInfo stencilView{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    stencilView.image = target.stencil.image; stencilView.viewType = VK_IMAGE_VIEW_TYPE_2D;
    stencilView.format = gSpriteStencilFormat;
    stencilView.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, 0, 1, 0, 1};
    if (vkCreateImageView(gDevice, &stencilView, nullptr, &target.stencil.view) != VK_SUCCESS) return fail();
    VkImageView attachments[] = {texture.view, target.stencil.view};
    VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fb.renderPass = gSpriteTextureRenderPass; fb.attachmentCount = 2; fb.pAttachments = attachments;
    fb.width = width; fb.height = height; fb.layers = 1;
    if (vkCreateFramebuffer(gDevice, &fb, nullptr, &target.framebuffer) != VK_SUCCESS) return fail();
    texture.width = width; texture.height = height;
    if (!allocateTextureDescriptor(texture)) return fail();
    try {
        gTextures.emplace(generation, texture);
        gRenderTargets.emplace(generation, target);
    } catch (...) {
        auto it = gTextures.find(generation);
        if (it != gTextures.end()) gTextures.erase(it);
        return fail();
    }
    return 1;
}

int renderVulkanDrawsToTarget(std::uint64_t generation,
    const FalkanaVkSpriteV1* draws, std::size_t drawCount) {
    auto targetIt = gRenderTargets.find(generation);
    if (gPaused || targetIt == gRenderTargets.end() || !draws || !drawCount ||
        !gSpritePipeline || !gSpriteTextureRenderPass) return 0;
    const auto& target = targetIt->second;
    if (drawCount > std::numeric_limits<std::size_t>::max() / (4u * sizeof(SpriteGpuVertex)) ||
        drawCount > std::numeric_limits<std::uint32_t>::max() / 6u) return 0;
    for (std::size_t i=0;i<drawCount;++i) {
        if (draws[i].draw_kind > 1u) return 0;
        auto texture = gTextures.find(draws[i].texture_generation);
        if (texture == gTextures.end() || !texture->second.descriptor) return 0;
        const auto pipeline = draws[i].shader_program_id
            ? customSpritePipelineForBlend(draws[i].shader_program_id, draws[i].blend_src,
                draws[i].blend_dst, draws[i].stencil_mode, draws[i].stencil_compare_op,
                draws[i].stencil_fail_op, draws[i].stencil_depth_fail_op, draws[i].stencil_pass_op)
            : spritePipelineForBlend(draws[i].blend_src, draws[i].blend_dst,
                draws[i].stencil_mode, draws[i].stencil_compare_op, draws[i].stencil_fail_op,
                draws[i].stencil_depth_fail_op, draws[i].stencil_pass_op);
        if (!pipeline) return 0;
    }
    if (vkDeviceWaitIdle(gDevice) != VK_SUCCESS) return 0;
    const VkDeviceSize vertexBytes = static_cast<VkDeviceSize>(drawCount * 4u * sizeof(SpriteGpuVertex));
    const VkDeviceSize indexBytes = static_cast<VkDeviceSize>(drawCount * 6u * sizeof(std::uint32_t));
    if (!ensureSpriteVertexBuffer(vertexBytes) || !ensureSpriteIndexBuffer(indexBytes)) return 0;
    auto* vertices = static_cast<SpriteGpuVertex*>(gSpriteVertexMapped);
    auto* indices = static_cast<std::uint32_t*>(gSpriteIndexMapped);
    for (std::size_t i=0;i<drawCount;++i) {
        const std::uint32_t base=static_cast<std::uint32_t>(i*4u);
        const std::size_t at=i*6u;
        const std::uint32_t pattern[6]={base,base+1u,base+2u,base+2u,base+1u,base+3u};
        std::copy(pattern,pattern+6,indices+at);
        for(std::size_t v=0;v<4;++v){
            const auto& src=draws[i].vertices[v]; auto& dst=vertices[i*4u+v];
            dst.x=src.x;dst.y=src.y;dst.u=src.u;dst.v=src.v;
            dst.r=src.r;dst.g=src.g;dst.b=src.b;dst.a=src.a;
        }
    }
    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool=gCommandPool;alloc.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;alloc.commandBufferCount=1;
    VkCommandBuffer cmd=VK_NULL_HANDLE;
    if(vkAllocateCommandBuffers(gDevice,&alloc,&cmd)!=VK_SUCCESS)return 0;
    auto finish=[&](int value){vkFreeCommandBuffers(gDevice,gCommandPool,1,&cmd);return value;};
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if(vkBeginCommandBuffer(cmd,&begin)!=VK_SUCCESS)return finish(0);
    VkClearValue clear[2]{};
    clear[0].color.float32[3]=0.f;clear[1].depthStencil.depth=1.f;clear[1].depthStencil.stencil=0;
    VkRenderPassBeginInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    rp.renderPass=gSpriteTextureRenderPass;rp.framebuffer=target.framebuffer;
    rp.renderArea.extent={target.width,target.height};rp.clearValueCount=2;rp.pClearValues=clear;
    vkCmdBeginRenderPass(cmd,&rp,VK_SUBPASS_CONTENTS_INLINE);
    VkViewport viewport{};viewport.width=static_cast<float>(target.width);viewport.height=static_cast<float>(target.height);
    viewport.minDepth=0.f;viewport.maxDepth=1.f;
    VkRect2D full{};full.extent={target.width,target.height};
    vkCmdSetViewport(cmd,0,1,&viewport);vkCmdSetScissor(cmd,0,1,&full);
    VkDeviceSize offset=0;vkCmdBindVertexBuffers(cmd,0,1,&gSpriteVertexBuffer,&offset);
    vkCmdBindIndexBuffer(cmd,gSpriteIndexBuffer,0,VK_INDEX_TYPE_UINT32);
    VkPipeline active=VK_NULL_HANDLE;
    for(std::size_t i=0;i<drawCount;++i){
        const auto& d=draws[i];
        const auto pipeline=d.shader_program_id
            ? customSpritePipelineForBlend(d.shader_program_id,d.blend_src,d.blend_dst,d.stencil_mode,
                d.stencil_compare_op,d.stencil_fail_op,d.stencil_depth_fail_op,d.stencil_pass_op)
            : spritePipelineForBlend(d.blend_src,d.blend_dst,d.stencil_mode,
                d.stencil_compare_op,d.stencil_fail_op,d.stencil_depth_fail_op,d.stencil_pass_op);
        if(!pipeline){vkCmdEndRenderPass(cmd);return finish(0);}
        if(active!=pipeline){vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);active=pipeline;}
        if(d.stencil_mode){vkCmdSetStencilReference(cmd,VK_STENCIL_FACE_FRONT_AND_BACK,d.stencil_reference);
            vkCmdSetStencilCompareMask(cmd,VK_STENCIL_FACE_FRONT_AND_BACK,d.stencil_compare_mask);
            vkCmdSetStencilWriteMask(cmd,VK_STENCIL_FACE_FRONT_AND_BACK,d.stencil_write_mask);}
        VkRect2D scissor{};bool skip=false;
        if(d.scissor_enabled){
            const std::int64_t left=std::max<std::int64_t>(0,d.scissor_x);
            const std::int64_t bottom=std::max<std::int64_t>(0,d.scissor_y);
            const std::int64_t right=std::min<std::int64_t>(target.width,static_cast<std::int64_t>(d.scissor_x)+d.scissor_width);
            const std::int64_t top=std::min<std::int64_t>(target.height,static_cast<std::int64_t>(d.scissor_y)+d.scissor_height);
            if(d.scissor_width<=0||d.scissor_height<=0||right<=left||top<=bottom)skip=true;
            else{scissor.offset={static_cast<std::int32_t>(left),static_cast<std::int32_t>(target.height-top)};
                scissor.extent={static_cast<std::uint32_t>(right-left),static_cast<std::uint32_t>(top-bottom)};}
        }else scissor.extent={target.width,target.height};
        if(skip)continue;
        vkCmdSetScissor(cmd,0,1,&scissor);
        const auto& tex=gTextures.find(d.texture_generation)->second;
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,gSpritePipelineLayout,0,1,&tex.descriptor,0,nullptr);
        vkCmdDrawIndexed(cmd,d.draw_kind==1u?3u:6u,1,static_cast<std::uint32_t>(i*6u),0,0);
    }
    vkCmdEndRenderPass(cmd);
    if(vkEndCommandBuffer(cmd)!=VK_SUCCESS)return finish(0);
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cmd;
    const VkResult submitted=vkQueueSubmit(gQueue,1,&submit,VK_NULL_HANDLE);
    const VkResult waited=submitted==VK_SUCCESS?vkQueueWaitIdle(gQueue):submitted;
    return finish(submitted==VK_SUCCESS&&waited==VK_SUCCESS?1:0);
}

bool createSurfaceAndSwapchain(ANativeWindow* window) {
    if(!window){error("surface/swapchain requires a valid ANativeWindow",VK_ERROR_INITIALIZATION_FAILED);return false;}
    VkResult r=VK_SUCCESS;
    if(!gSurface){
        VkAndroidSurfaceCreateInfoKHR surfaceInfo{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
        surfaceInfo.window=window;
        r=vkCreateAndroidSurfaceKHR(gInstance,&surfaceInfo,nullptr,&gSurface);
        if(r!=VK_SUCCESS){error("vkCreateAndroidSurfaceKHR(surface rebuild)",r);return false;}
    }
    // A device can expose multiple graphics queues, and not every graphics
    // family is guaranteed to support Android presentation. All graphics
    // families were enabled at device creation; select the first family that
    // can both render and present this concrete Android surface.
    std::uint32_t presentFamily=UINT32_MAX;
    for(const auto family:gGraphicsQueueFamilies){
        VkBool32 canPresent=VK_FALSE;
        r=vkGetPhysicalDeviceSurfaceSupportKHR(gPhysical,family,gSurface,&canPresent);
        if(r==VK_SUCCESS && canPresent){presentFamily=family;break;}
    }
    if(presentFamily==UINT32_MAX){
        error("no enabled Vulkan graphics queue family can present to the Android surface",
              VK_ERROR_FEATURE_NOT_PRESENT);
        return false;
    }
    if(presentFamily!=gQueueFamily){
        if(vkDeviceWaitIdle(gDevice)!=VK_SUCCESS){
            error("vkDeviceWaitIdle before selecting Android present queue",VK_ERROR_DEVICE_LOST);
            return false;
        }
        // The upload command pool is family-specific. Swapchain command buffers
        // have already been released by destroySwapchain() on recreation.
        if(gCommandPool){
            if(!gCommands.empty()){
                error("cannot switch present queue while swapchain command buffers remain allocated",
                      VK_ERROR_INITIALIZATION_FAILED);
                return false;
            }
            vkDestroyCommandPool(gDevice,gCommandPool,nullptr);
            gCommandPool=VK_NULL_HANDLE;
        }
        gQueueFamily=presentFamily;
        vkGetDeviceQueue(gDevice,gQueueFamily,0,&gQueue);
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex=gQueueFamily;
        poolInfo.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        r=vkCreateCommandPool(gDevice,&poolInfo,nullptr,&gCommandPool);
        if(r!=VK_SUCCESS){error("vkCreateCommandPool(selected present queue)",r);return false;}
    }
    VkSurfaceCapabilitiesKHR caps{};r=vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gPhysical,gSurface,&caps);
    if(r!=VK_SUCCESS){error("vkGetPhysicalDeviceSurfaceCapabilitiesKHR",r);return false;}
    std::uint32_t fn=0;r=vkGetPhysicalDeviceSurfaceFormatsKHR(gPhysical,gSurface,&fn,nullptr);
    if(r!=VK_SUCCESS){error("vkGetPhysicalDeviceSurfaceFormatsKHR(count)",r);return false;}
    if(!fn){error("no surface formats",VK_ERROR_FORMAT_NOT_SUPPORTED);return false;}
    std::vector<VkSurfaceFormatKHR> formats(fn);r=vkGetPhysicalDeviceSurfaceFormatsKHR(gPhysical,gSurface,&fn,formats.data());
    if(r!=VK_SUCCESS){error("vkGetPhysicalDeviceSurfaceFormatsKHR(list)",r);return false;}
    formats.resize(fn);
    auto chosen=formats.front();
    for(auto f:formats)if(f.format==VK_FORMAT_R8G8B8A8_UNORM||f.format==VK_FORMAT_B8G8R8A8_UNORM){chosen=f;break;}
    gFormat=chosen.format;
    VkExtent2D extent=caps.currentExtent;
    if(extent.width==UINT32_MAX){extent.width=std::clamp<std::uint32_t>(ANativeWindow_getWidth(window),caps.minImageExtent.width,caps.maxImageExtent.width);extent.height=std::clamp<std::uint32_t>(ANativeWindow_getHeight(window),caps.minImageExtent.height,caps.maxImageExtent.height);}
    gExtent=extent;
    __android_log_print(ANDROID_LOG_INFO, "FalkanaVulkan",
        "FALKANA_VK_SURFACE_TRANSFORM current=0x%x supported=0x%x identity_supported=%s extent=%ux%u native=%dx%d min_extent=%ux%u max_extent=%ux%u",
        static_cast<unsigned int>(caps.currentTransform),
        static_cast<unsigned int>(caps.supportedTransforms),
        (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) ? "yes" : "no",
        extent.width, extent.height, ANativeWindow_getWidth(window), ANativeWindow_getHeight(window),
        caps.minImageExtent.width, caps.minImageExtent.height,
        caps.maxImageExtent.width, caps.maxImageExtent.height);
    std::uint32_t imageCount=std::max(caps.minImageCount+1,2u);if(caps.maxImageCount&&imageCount>caps.maxImageCount)imageCount=caps.maxImageCount;
    VkCompositeAlphaFlagBitsKHR composite=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    const VkCompositeAlphaFlagBitsKHR alphaModes[]={VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR};
    for(auto mode:alphaModes)if(caps.supportedCompositeAlpha&mode){composite=mode;break;}
    VkImageUsageFlags usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if(!(caps.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_DST_BIT)){error("surface does not support transfer-destination swapchain images",VK_ERROR_FEATURE_NOT_PRESENT);return false;}
    gSwapchainColorAttachment = (caps.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0;
    if (gSwapchainColorAttachment) usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    VkSwapchainCreateInfoKHR si{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};si.surface=gSurface;si.minImageCount=imageCount;si.imageFormat=gFormat;si.imageColorSpace=chosen.colorSpace;si.imageExtent=extent;si.imageArrayLayers=1;si.imageUsage=usage;si.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;si.preTransform=caps.currentTransform;si.compositeAlpha=composite;si.presentMode=VK_PRESENT_MODE_FIFO_KHR;si.clipped=VK_TRUE;
    r=vkCreateSwapchainKHR(gDevice,&si,nullptr,&gSwapchain);if(r!=VK_SUCCESS){error("vkCreateSwapchainKHR",r);return false;}
    r=vkGetSwapchainImagesKHR(gDevice,gSwapchain,&imageCount,nullptr);
    if(r!=VK_SUCCESS||!imageCount){error("vkGetSwapchainImagesKHR(count)",r==VK_SUCCESS?VK_ERROR_INITIALIZATION_FAILED:r);return false;}
    gImages.resize(imageCount);
    r=vkGetSwapchainImagesKHR(gDevice,gSwapchain,&imageCount,gImages.data());
    if(r!=VK_SUCCESS){error("vkGetSwapchainImagesKHR(list)",r);gImages.clear();return false;}
    gImages.resize(imageCount);
    if (gSwapchainColorAttachment) {
        gViews.reserve(gImages.size());
        for (auto image : gImages) {
            VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            viewInfo.image=image; viewInfo.viewType=VK_IMAGE_VIEW_TYPE_2D; viewInfo.format=gFormat;
            viewInfo.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
            VkImageView view=VK_NULL_HANDLE;
            r=vkCreateImageView(gDevice,&viewInfo,nullptr,&view);
            if(r!=VK_SUCCESS){error("vkCreateImageView(swapchain)",r);return false;}
            gViews.push_back(view);
        }
    }
    VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    gCompletePerImage.resize(imageCount,VK_NULL_HANDLE);
    for(std::uint32_t i=0;i<imageCount;++i){
        r=vkCreateSemaphore(gDevice,&semaphoreInfo,nullptr,&gCompletePerImage[i]);
        if(r!=VK_SUCCESS){error("vkCreateSemaphore(present-per-image)",r);return false;}
    }
    // Device preparation already creates the command pool used by texture uploads.
    // Keep that pool alive across surface/swapchain creation and recreation.
    if(!gCommandPool){
        VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pi.queueFamilyIndex=gQueueFamily;
        pi.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        if((r=vkCreateCommandPool(gDevice,&pi,nullptr,&gCommandPool))!=VK_SUCCESS){
            error("vkCreateCommandPool(swapchain)",r);
            return false;
        }
    }
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};cai.commandPool=gCommandPool;cai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;cai.commandBufferCount=1;
    VkCommandBuffer cmd{};if((r=vkAllocateCommandBuffers(gDevice,&cai,&cmd))!=VK_SUCCESS){error("vkAllocateCommandBuffers",r);return false;}gCommands.push_back(cmd);
    if (gSwapchainColorAttachment && !gViews.empty()) {
        if (!createSpriteRenderObjects()) return false;
        std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
            "sprite render pass/framebuffers/pipeline initialized; draw submission pending");
    }
    gDiag.flags|=FALKANA_VK_SWAPCHAIN_READY;return true;
}

bool recreateSwapchainAfterOutOfDate(const char* stage) {
    if (!gDevice || !gWindow) {
        error("swapchain recreation has no live device/window", VK_ERROR_INITIALIZATION_FAILED);
        return false;
    }
    std::fprintf(stderr,
        "FALKANA_VK_SWAPCHAIN_RECOVERY stage=%s status=BEGIN native=%dx%d old_extent=%ux%u\n",
        stage ? stage : "unknown", ANativeWindow_getWidth(gWindow),
        ANativeWindow_getHeight(gWindow), gExtent.width, gExtent.height);
    gDiag.flags &= ~(FALKANA_VK_SWAPCHAIN_READY | FALKANA_VK_FRAME_PRESENTED);
    destroySwapchain();
    if (!createSurfaceAndSwapchain(gWindow)) {
        gDiag.flags &= ~(FALKANA_VK_SWAPCHAIN_READY | FALKANA_VK_FRAME_PRESENTED);
        std::fprintf(stderr,
            "FALKANA_VK_SWAPCHAIN_RECOVERY stage=%s status=FAILED policy=KEEP_GLES_OWNER\n",
            stage ? stage : "unknown");
        return false;
    }
    std::fprintf(stderr,
        "FALKANA_VK_SWAPCHAIN_RECOVERY stage=%s status=READY extent=%ux%u native=%dx%d\n",
        stage ? stage : "unknown", gExtent.width, gExtent.height,
        ANativeWindow_getWidth(gWindow), ANativeWindow_getHeight(gWindow));
    return true;
}

[[maybe_unused]] bool presentClearFrame() {
    if(gPaused||!gSwapchain)return false;
    VkResult r=vkWaitForFences(gDevice,1,&gFence,VK_TRUE,UINT64_MAX);if(r!=VK_SUCCESS){error("vkWaitForFences",r);return false;}
    std::uint32_t index=0;r=vkAcquireNextImageKHR(gDevice,gSwapchain,UINT64_MAX,gAcquire,VK_NULL_HANDLE,&index);
    if(r!=VK_SUCCESS&&r!=VK_SUBOPTIMAL_KHR){error("vkAcquireNextImageKHR",r);return false;}
    if(index>=gCompletePerImage.size()){error("acquired image index has no present semaphore",VK_ERROR_INITIALIZATION_FAILED);return false;}
    VkCommandBuffer cmd=gCommands[0];vkResetCommandBuffer(cmd,0);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if((r=vkBeginCommandBuffer(cmd,&bi))!=VK_SUCCESS){error("vkBeginCommandBuffer",r);return false;}
    VkImageMemoryBarrier toClear{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};toClear.srcAccessMask=0;toClear.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;toClear.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;toClear.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;toClear.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;toClear.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;toClear.image=gImages[index];toClear.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&toClear);
    VkClearColorValue color{{0.015f,0.025f,0.045f,1.f}};VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    vkCmdClearColorImage(cmd,gImages[index],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,&color,1,&range);
    VkImageMemoryBarrier toPresent=toClear;toPresent.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;toPresent.dstAccessMask=0;toPresent.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;toPresent.newLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,nullptr,0,nullptr,1,&toPresent);
    if((r=vkEndCommandBuffer(cmd))!=VK_SUCCESS){error("vkEndCommandBuffer",r);return false;}
    VkPipelineStageFlags waitStage=VK_PIPELINE_STAGE_TRANSFER_BIT;VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.waitSemaphoreCount=1;submit.pWaitSemaphores=&gAcquire;submit.pWaitDstStageMask=&waitStage;submit.commandBufferCount=1;submit.pCommandBuffers=&cmd;submit.signalSemaphoreCount=1;submit.pSignalSemaphores=&gCompletePerImage[index];
    if((r=vkResetFences(gDevice,1,&gFence))!=VK_SUCCESS){error("vkResetFences",r);return false;}
    if((r=vkQueueSubmit(gQueue,1,&submit,gFence))!=VK_SUCCESS){error("vkQueueSubmit",r);return false;}
    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};present.waitSemaphoreCount=1;present.pWaitSemaphores=&gCompletePerImage[index];present.swapchainCount=1;present.pSwapchains=&gSwapchain;present.pImageIndices=&index;
    r=vkQueuePresentKHR(gQueue,&present);if(r!=VK_SUCCESS&&r!=VK_SUBOPTIMAL_KHR){error("vkQueuePresentKHR",r);return false;}
    gDiag.flags|=FALKANA_VK_FRAME_PRESENTED;return true;
}
}

extern "C" __attribute__((visibility("default"))) const FalkanaVkDiagnosticsV1* falkana_vk_get_diagnostics_v1(){return &gDiag;}
extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_prepare_device_v1(){
    std::lock_guard<std::mutex> lock(gMutex);
    if(gDevice&&gCommandPool)return 1;
    if(gInstance||gDevice||gWindow)destroyAll();
    gDiag.flags=0;
    gDiag.last_error[0]='\0';
    gDiag.physical_device[0]='\0';
    gDiag.backend_path[0]='\0';
    std::snprintf(gDiag.api_version,sizeof(gDiag.api_version),"Vulkan 1.1");
    if(!createInstance()||!chooseDevice()||!createDevice()){destroyAll();return 0;}
    return 1;
}
extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_start_v1(void* nativeWindow,std::uint32_t,std::uint32_t){
    std::lock_guard<std::mutex> lock(gMutex);
    auto* window=static_cast<ANativeWindow*>(nativeWindow);
    if(!window){std::snprintf(gDiag.last_error,sizeof(gDiag.last_error),"null ANativeWindow");return 0;}
    if(!gDevice||!gCommandPool){
        if(gInstance||gDevice||gWindow)destroyAll();
        gDiag.flags=0;
        gDiag.last_error[0]='\0';
        gDiag.physical_device[0]='\0';
        gDiag.backend_path[0]='\0';
        std::snprintf(gDiag.api_version,sizeof(gDiag.api_version),"Vulkan 1.1");
        if(!createInstance()||!chooseDevice()||!createDevice()){destroyAll();return 0;}
    }
    if(gSwapchain||gSurface)destroySwapchain();
    if(gWindow){ANativeWindow_release(gWindow);gWindow=nullptr;}
    ANativeWindow_acquire(window);
    gWindow=window;
    if(!createSurfaceAndSwapchain(window)){destroyAll();return 0;}
    std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
        "surface/swapchain ready; no frame presented; original GLES remains presentation owner");
    return 1;
}
extern "C" __attribute__((visibility("default"))) void falkana_vk_backend_surface_changed_v1(
    void* w, std::uint32_t callbackWidth, std::uint32_t callbackHeight) {
    std::lock_guard<std::mutex> lock(gMutex);
    auto* window = static_cast<ANativeWindow*>(w);
    if (!window || !gDevice) return;

    // Android can deliver a transient zero-sized surface while the Activity
    // changes orientation or recreates its window. Do not tear down a valid
    // swapchain until a usable size is available.
    if (callbackWidth == 0 || callbackHeight == 0) {
        std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
            "ignored transient zero-size surface callback (%u x %u); keeping current swapchain",
            callbackWidth, callbackHeight);
        return;
    }

    const int windowWidth = ANativeWindow_getWidth(window);
    const int windowHeight = ANativeWindow_getHeight(window);
    if (windowWidth <= 0 || windowHeight <= 0) {
        std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
            "ignored surface callback (%u x %u): ANativeWindow size is not ready (%d x %d)",
            callbackWidth, callbackHeight, windowWidth, windowHeight);
        return;
    }

    // A non-zero callback is the point at which it is safe to replace the
    // previous surface. destroySwapchain waits for device idle before freeing
    // framebuffers, command buffers, semaphores, views, and the old surface.
    destroySwapchain();
    if (gWindow) ANativeWindow_release(gWindow);
    ANativeWindow_acquire(window);
    gWindow = window;

    if (createSurfaceAndSwapchain(window)) {
        std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
            "surface recreated: callback=%u x %u native=%d x %d swapchain=%u x %u; "
            "original GLES remains presentation owner",
            callbackWidth, callbackHeight, windowWidth, windowHeight,
            gExtent.width, gExtent.height);
    } else {
        std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
            "surface recreation failed: callback=%u x %u native=%d x %d",
            callbackWidth, callbackHeight, windowWidth, windowHeight);
    }
}
extern "C" __attribute__((visibility("default"))) void falkana_vk_backend_pause_v1(){std::lock_guard<std::mutex> lock(gMutex);gPaused=true;if(gDevice)vkDeviceWaitIdle(gDevice);}
extern "C" __attribute__((visibility("default"))) void falkana_vk_backend_resume_v1(){std::lock_guard<std::mutex> lock(gMutex);gPaused=false;}
extern "C" __attribute__((visibility("default"))) void falkana_vk_backend_stop_v1(){std::lock_guard<std::mutex> lock(gMutex);destroyAll();}
extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_load_sprite_shaders_v1(
    const void* vertexBytes, std::size_t vertexSize,
    const void* fragmentBytes, std::size_t fragmentSize) {
    std::lock_guard<std::mutex> lock(gMutex);
    auto validSpirv = [](const void* bytes, std::size_t size) {
        if (!bytes || size < 20 || (size % 4u) != 0u) return false;
        std::uint32_t magic = 0;
        std::memcpy(&magic, bytes, sizeof(magic));
        return magic == 0x07230203u;
    };
    if (!gDevice || !validSpirv(vertexBytes, vertexSize) ||
        !validSpirv(fragmentBytes, fragmentSize)) {
        std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
            "sprite shader load requires device-ready and valid SPIR-V modules");
        return 0;
    }
    VkShaderModuleCreateInfo vertexInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    vertexInfo.codeSize = vertexSize;
    vertexInfo.pCode = static_cast<const std::uint32_t*>(vertexBytes);
    VkShaderModule vertex = VK_NULL_HANDLE;
    VkResult result = vkCreateShaderModule(gDevice, &vertexInfo, nullptr, &vertex);
    if (result != VK_SUCCESS) { error("vkCreateShaderModule(vertex)", result); return 0; }

    VkShaderModuleCreateInfo fragmentInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    fragmentInfo.codeSize = fragmentSize;
    fragmentInfo.pCode = static_cast<const std::uint32_t*>(fragmentBytes);
    VkShaderModule fragment = VK_NULL_HANDLE;
    result = vkCreateShaderModule(gDevice, &fragmentInfo, nullptr, &fragment);
    if (result != VK_SUCCESS) {
        vkDestroyShaderModule(gDevice, vertex, nullptr);
        error("vkCreateShaderModule(fragment)", result);
        return 0;
    }
    if (gSpriteVertexShader) vkDestroyShaderModule(gDevice, gSpriteVertexShader, nullptr);
    if (gSpriteFragmentShader) vkDestroyShaderModule(gDevice, gSpriteFragmentShader, nullptr);
    gSpriteVertexShader = vertex;
    gSpriteFragmentShader = fragment;
    // Surface creation may have preceded shader loading. Rebuild the render
    // objects now so a previously pending pipeline is actually created and
    // all retained textures receive fresh descriptor sets.
    if (gSpriteRenderPass) {
        destroySpriteRenderObjects();
        if (!createSpriteRenderObjects()) {
            std::snprintf(gDiag.last_error, sizeof(gDiag.last_error),
                "sprite render objects could not be rebuilt after shader load");
            return 0;
        }
    }
    std::snprintf(gDiag.last_error, sizeof(gDiag.last_error), "sprite SPIR-V modules loaded; pipeline_ready=%s",
        gSpritePipeline ? "yes" : "no");
    return 1;
}

extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_register_custom_shader_v1(
    std::uint64_t programId, const void* vertexBytes, std::size_t vertexSize,
    const void* fragmentBytes, std::size_t fragmentSize) {
    std::lock_guard<std::mutex> lock(gMutex);
    auto validSpirv = [](const void* bytes, std::size_t size) {
        if (!bytes || size < 20 || (size % 4u) != 0u) return false;
        std::uint32_t magic = 0; std::memcpy(&magic, bytes, sizeof(magic));
        return magic == 0x07230203u;
    };
    if (!programId || !gDevice || !gSpritePipelineLayout || !gSpriteRenderPass ||
        !validSpirv(vertexBytes, vertexSize) || !validSpirv(fragmentBytes, fragmentSize)) return 0;
    VkShaderModuleCreateInfo vi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    vi.codeSize = vertexSize; vi.pCode = static_cast<const std::uint32_t*>(vertexBytes);
    VkShaderModule vertex = VK_NULL_HANDLE, fragment = VK_NULL_HANDLE;
    VkResult result = vkCreateShaderModule(gDevice, &vi, nullptr, &vertex);
    if (result != VK_SUCCESS) { error("vkCreateShaderModule(custom vertex)", result); return 0; }
    VkShaderModuleCreateInfo fi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    fi.codeSize = fragmentSize; fi.pCode = static_cast<const std::uint32_t*>(fragmentBytes);
    result = vkCreateShaderModule(gDevice, &fi, nullptr, &fragment);
    if (result != VK_SUCCESS) { vkDestroyShaderModule(gDevice, vertex, nullptr); error("vkCreateShaderModule(custom fragment)", result); return 0; }
    auto old = gCustomShaderModules.find(programId);
    if (old != gCustomShaderModules.end()) {
        for (auto& variant : gCustomSpritePipelines[programId])
            if (variant.second) vkDestroyPipeline(gDevice, variant.second, nullptr);
        gCustomSpritePipelines.erase(programId);
        if (old->second.vertex) vkDestroyShaderModule(gDevice, old->second.vertex, nullptr);
        if (old->second.fragment) vkDestroyShaderModule(gDevice, old->second.fragment, nullptr);
        old->second = {vertex, fragment};
    } else {
        try { gCustomShaderModules.emplace(programId, CustomShaderModules{vertex, fragment}); }
        catch (...) { vkDestroyShaderModule(gDevice, vertex, nullptr); vkDestroyShaderModule(gDevice, fragment, nullptr); return 0; }
    }
    return 1;
}

extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_render_draws_v1(
    const FalkanaVkSpriteV1* draws, std::size_t drawCount) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gPaused || !draws || !drawCount || !gDevice || !gSwapchain || !gSpritePipeline ||
        !gSpriteRenderPass || gSpriteFramebuffers.empty() || gCommands.empty()) return 0;
    if (drawCount > (std::numeric_limits<std::size_t>::max() / (4u * sizeof(SpriteGpuVertex))) ||
        drawCount > (std::numeric_limits<std::size_t>::max() / (6u * sizeof(std::uint32_t))) ||
        drawCount > (static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()) / 6u)) return 0;
    for (std::size_t i = 0; i < drawCount; ++i) {
        if (draws[i].draw_kind > 1u) return 0;
        auto it = gTextures.find(draws[i].texture_generation);
        if (it == gTextures.end()) return 0;

        // Textures may be uploaded as soon as the Vulkan device is ready,
        // before the sprite descriptor layout/pool is created with the swapchain.
        // Keep those image resources and finish their descriptor binding lazily
        // once the renderer objects are available instead of rejecting them
        // permanently on every subsequent frame.
        if (!it->second.descriptor && !allocateTextureDescriptor(it->second)) return 0;

        const auto pipeline = draws[i].shader_program_id
            ? customSpritePipelineForBlend(draws[i].shader_program_id, draws[i].blend_src,
                draws[i].blend_dst, draws[i].stencil_mode, draws[i].stencil_compare_op,
                draws[i].stencil_fail_op, draws[i].stencil_depth_fail_op, draws[i].stencil_pass_op)
            : spritePipelineForBlend(draws[i].blend_src, draws[i].blend_dst, draws[i].stencil_mode,
                draws[i].stencil_compare_op, draws[i].stencil_fail_op,
                draws[i].stencil_depth_fail_op, draws[i].stencil_pass_op);
        if (!pipeline) return 0;
    }

    // Wait only before reusing the single-frame command buffer and mapped
    // vertex memory. Presentation itself waits on the per-image semaphore.
    VkResult result = vkWaitForFences(gDevice, 1, &gFence, VK_TRUE, UINT64_MAX);
    if (result != VK_SUCCESS) { error("vkWaitForFences(sprite)", result); return 0; }

    const std::size_t vertexCount = drawCount * 4u;
    if (drawCount > std::numeric_limits<std::size_t>::max() / (6u * sizeof(std::uint32_t)))
        return 0;
    const VkDeviceSize byteCount = static_cast<VkDeviceSize>(vertexCount * sizeof(SpriteGpuVertex));
    const VkDeviceSize indexBytes = static_cast<VkDeviceSize>(drawCount * 6u * sizeof(std::uint32_t));
    if (!ensureSpriteVertexBuffer(byteCount) || !ensureSpriteIndexBuffer(indexBytes)) return 0;

    auto* output = static_cast<SpriteGpuVertex*>(gSpriteVertexMapped);
    auto* indexOutput = static_cast<std::uint32_t*>(gSpriteIndexMapped);
    for (std::size_t i = 0; i < drawCount; ++i) {
        const std::uint32_t base = static_cast<std::uint32_t>(i * 4u);
        const std::size_t at = i * 6u;
        // Keep all draw commands in one ordered stream. Grid entries use the
        // original three indexed vertices; sprite entries use the quad's six indices.
        indexOutput[at + 0u] = base + 0u;
        indexOutput[at + 1u] = base + 1u;
        indexOutput[at + 2u] = base + 2u;
        indexOutput[at + 3u] = base + 2u;
        indexOutput[at + 4u] = base + 1u;
        indexOutput[at + 5u] = base + 3u;
    }
    for (std::size_t i = 0; i < drawCount; ++i) {
        for (std::size_t v = 0; v < 4; ++v) {
            const auto& source = draws[i].vertices[v];
            auto& target = output[i * 4u + v];
            target.x = source.x; target.y = source.y; target.u = source.u; target.v = source.v;
            target.r = source.r; target.g = source.g; target.b = source.b; target.a = source.a;
        }
    }

    std::uint32_t imageIndex = 0;
    result = vkAcquireNextImageKHR(gDevice, gSwapchain, UINT64_MAX, gAcquire, VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchainAfterOutOfDate("acquire");
        return 0;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        error("vkAcquireNextImageKHR(sprite)", result); return 0;
    }
    if (imageIndex >= gSpriteFramebuffers.size() || imageIndex >= gCompletePerImage.size()) {
        error("acquired sprite image index has no framebuffer/semaphore", VK_ERROR_INITIALIZATION_FAILED);
        return 0;
    }

    VkCommandBuffer cmd = gCommands[0];
    result = vkResetCommandBuffer(cmd, 0);
    if (result != VK_SUCCESS) { error("vkResetCommandBuffer(sprite)", result); return 0; }
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    result = vkBeginCommandBuffer(cmd, &begin);
    if (result != VK_SUCCESS) { error("vkBeginCommandBuffer(sprite)", result); return 0; }

    VkClearValue clear[2]{};
    clear[0].color.float32[0] = 0.015f; clear[0].color.float32[1] = 0.025f;
    clear[0].color.float32[2] = 0.045f; clear[0].color.float32[3] = 1.0f;
    clear[1].depthStencil.depth = 1.0f;
    clear[1].depthStencil.stencil = 0;
    VkRenderPassBeginInfo render{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    render.renderPass = gSpriteRenderPass;
    render.framebuffer = gSpriteFramebuffers[imageIndex];
    render.renderArea.extent = gExtent;
    render.clearValueCount = 2; render.pClearValues = clear;
    vkCmdBeginRenderPass(cmd, &render, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.x = 0.0f; viewport.y = 0.0f;
    viewport.width = static_cast<float>(gExtent.width);
    viewport.height = static_cast<float>(gExtent.height);
    viewport.minDepth = 0.0f; viewport.maxDepth = 1.0f;
    VkRect2D scissor{}; scissor.extent = gExtent;
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    VkDeviceSize vertexOffset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &gSpriteVertexBuffer, &vertexOffset);
    vkCmdBindIndexBuffer(cmd, gSpriteIndexBuffer, 0, VK_INDEX_TYPE_UINT32);

    VkPipeline activePipeline = VK_NULL_HANDLE;
    for (std::size_t i = 0; i < drawCount; ++i) {
        const auto pipeline = draws[i].shader_program_id
            ? customSpritePipelineForBlend(draws[i].shader_program_id, draws[i].blend_src, draws[i].blend_dst,
                draws[i].stencil_mode, draws[i].stencil_compare_op, draws[i].stencil_fail_op,
                draws[i].stencil_depth_fail_op, draws[i].stencil_pass_op)
            : spritePipelineForBlend(draws[i].blend_src, draws[i].blend_dst, draws[i].stencil_mode,
                draws[i].stencil_compare_op, draws[i].stencil_fail_op,
                draws[i].stencil_depth_fail_op, draws[i].stencil_pass_op);
        if (!pipeline) {
            vkCmdEndRenderPass(cmd);
            error("sprite blend pipeline disappeared during recording", VK_ERROR_INITIALIZATION_FAILED);
            return 0;
        }
        if (pipeline != activePipeline) {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
            activePipeline = pipeline;
        }
        // GL_SCISSOR_BOX is bottom-left based; Vulkan VkRect2D is top-left based.
        // Clamp in signed 64-bit space to avoid overflow from hostile/invalid GL state.
        VkRect2D drawScissor{};
        bool skipScissoredDraw = false;
        if (draws[i].scissor_enabled != 0u) {
            const std::int64_t left = std::max<std::int64_t>(0, draws[i].scissor_x);
            const std::int64_t bottom = std::max<std::int64_t>(0, draws[i].scissor_y);
            const std::int64_t right = std::min<std::int64_t>(gExtent.width,
                static_cast<std::int64_t>(draws[i].scissor_x) + draws[i].scissor_width);
            const std::int64_t topGl = std::min<std::int64_t>(gExtent.height,
                static_cast<std::int64_t>(draws[i].scissor_y) + draws[i].scissor_height);
            const std::int64_t clampedLeft = std::min<std::int64_t>(left, gExtent.width);
            const std::int64_t clampedBottom = std::min<std::int64_t>(bottom, gExtent.height);
            if (draws[i].scissor_width <= 0 || draws[i].scissor_height <= 0 ||
                right <= clampedLeft || topGl <= clampedBottom) {
                skipScissoredDraw = true;
            } else {
                drawScissor.offset.x = static_cast<std::int32_t>(clampedLeft);
                drawScissor.offset.y = static_cast<std::int32_t>(gExtent.height - topGl);
                drawScissor.extent.width = static_cast<std::uint32_t>(right - clampedLeft);
                drawScissor.extent.height = static_cast<std::uint32_t>(topGl - clampedBottom);
            }
        } else {
            drawScissor.extent = gExtent;
        }
        if (!skipScissoredDraw) vkCmdSetScissor(cmd, 0, 1, &drawScissor);
        const auto& texture = gTextures.find(draws[i].texture_generation)->second;
        if (draws[i].stencil_mode != 0u) {
            vkCmdSetStencilReference(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, draws[i].stencil_reference);
            vkCmdSetStencilCompareMask(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, draws[i].stencil_compare_mask);
            vkCmdSetStencilWriteMask(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, draws[i].stencil_write_mask);
        }
        if (skipScissoredDraw) continue;
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, gSpritePipelineLayout,
            0, 1, &texture.descriptor, 0, nullptr);
        vkCmdDrawIndexed(cmd, draws[i].draw_kind == 1u ? 3u : 6u, 1,
            static_cast<std::uint32_t>(i * 6u), 0, 0);
    }
    vkCmdEndRenderPass(cmd);
    result = vkEndCommandBuffer(cmd);
    if (result != VK_SUCCESS) { error("vkEndCommandBuffer(sprite)", result); return 0; }

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1; submit.pWaitSemaphores = &gAcquire;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1; submit.pCommandBuffers = &cmd;
    submit.signalSemaphoreCount = 1; submit.pSignalSemaphores = &gCompletePerImage[imageIndex];
    result = vkResetFences(gDevice, 1, &gFence);
    if (result != VK_SUCCESS) { error("vkResetFences(sprite)", result); return 0; }
    result = vkQueueSubmit(gQueue, 1, &submit, gFence);
    if (result != VK_SUCCESS) { error("vkQueueSubmit(sprite)", result); return 0; }

    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1; present.pWaitSemaphores = &gCompletePerImage[imageIndex];
    present.swapchainCount = 1; present.pSwapchains = &gSwapchain; present.pImageIndices = &imageIndex;
    result = vkQueuePresentKHR(gQueue, &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchainAfterOutOfDate("present");
        return 0;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        error("vkQueuePresentKHR(sprite)", result); return 0;
    }
    gDiag.flags |= FALKANA_VK_FRAME_PRESENTED;
    return 1;
}


extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_render_sprites_v1(
    const FalkanaVkSpriteV1* sprites, std::size_t spriteCount) {
    return falkana_vk_backend_render_draws_v1(sprites, spriteCount);
}

extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_render_meshes_v1(
    const FalkanaVkVertexV1* vertices, std::size_t vertexCount,
    const std::uint16_t* indices, std::size_t indexCount,
    const FalkanaVkMeshV1* meshes, std::size_t meshCount) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gPaused || !vertices || !indices || !meshes || !vertexCount || !indexCount || !meshCount ||
        !gDevice || !gSwapchain || !gSpritePipeline || !gSpriteRenderPass ||
        gSpriteFramebuffers.empty() || gCommands.empty()) return 0;
    if (vertexCount > std::numeric_limits<std::size_t>::max() / sizeof(SpriteGpuVertex) ||
        indexCount > std::numeric_limits<std::size_t>::max() / sizeof(std::uint32_t) ||
        indexCount > std::numeric_limits<std::uint32_t>::max()) return 0;

    // Validate every range and referenced vertex before touching mapped GPU buffers.
    for (std::size_t i = 0; i < meshCount; ++i) {
        const auto& mesh = meshes[i];
        const std::uint64_t end = static_cast<std::uint64_t>(mesh.first_index) + mesh.index_count;
        if (!mesh.index_count || (mesh.index_count % 3u) != 0u || end > indexCount)
            return 0;
        const auto texture = gTextures.find(mesh.texture_generation);
        if (texture == gTextures.end()) return 0;
        if (!texture->second.descriptor && !allocateTextureDescriptor(texture->second)) return 0;
        if (!spritePipelineForBlend(mesh.blend_src, mesh.blend_dst, mesh.stencil_mode,
            mesh.stencil_compare_op, mesh.stencil_fail_op, mesh.stencil_depth_fail_op,
            mesh.stencil_pass_op)) return 0;
        for (std::uint32_t j = 0; j < mesh.index_count; ++j)
            if (indices[mesh.first_index + j] >= vertexCount) return 0;
    }

    VkResult result = vkWaitForFences(gDevice, 1, &gFence, VK_TRUE, UINT64_MAX);
    if (result != VK_SUCCESS) { error("vkWaitForFences(mesh)", result); return 0; }
    const VkDeviceSize vertexBytes = static_cast<VkDeviceSize>(vertexCount * sizeof(SpriteGpuVertex));
    const VkDeviceSize indexBytes = static_cast<VkDeviceSize>(indexCount * sizeof(std::uint32_t));
    if (!ensureSpriteVertexBuffer(vertexBytes) || !ensureSpriteIndexBuffer(indexBytes)) return 0;

    // Preserve the caller's vertex/index topology. Only widen 16-bit indices to
    // the backend's reusable UINT32 index buffer; no triangle-to-quad expansion.
    std::memcpy(gSpriteVertexMapped, vertices, static_cast<std::size_t>(vertexBytes));
    auto* gpuIndices = static_cast<std::uint32_t*>(gSpriteIndexMapped);
    for (std::size_t i = 0; i < indexCount; ++i) gpuIndices[i] = indices[i];

    std::uint32_t imageIndex = 0;
    result = vkAcquireNextImageKHR(gDevice, gSwapchain, UINT64_MAX, gAcquire, VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchainAfterOutOfDate("mesh acquire");
        return 0;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        error("vkAcquireNextImageKHR(mesh)", result); return 0;
    }
    if (imageIndex >= gSpriteFramebuffers.size() || imageIndex >= gCompletePerImage.size()) {
        error("acquired mesh image index has no framebuffer/semaphore", VK_ERROR_INITIALIZATION_FAILED);
        return 0;
    }

    VkCommandBuffer cmd = gCommands[0];
    result = vkResetCommandBuffer(cmd, 0);
    if (result != VK_SUCCESS) { error("vkResetCommandBuffer(mesh)", result); return 0; }
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    result = vkBeginCommandBuffer(cmd, &begin);
    if (result != VK_SUCCESS) { error("vkBeginCommandBuffer(mesh)", result); return 0; }

    VkClearValue clear[2]{};
    clear[0].color.float32[0] = 0.015f; clear[0].color.float32[1] = 0.025f;
    clear[0].color.float32[2] = 0.045f; clear[0].color.float32[3] = 1.0f;
    clear[1].depthStencil.depth = 1.0f;
    clear[1].depthStencil.stencil = 0;
    VkRenderPassBeginInfo render{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    render.renderPass = gSpriteRenderPass;
    render.framebuffer = gSpriteFramebuffers[imageIndex];
    render.renderArea.extent = gExtent;
    render.clearValueCount = 2; render.pClearValues = clear;
    vkCmdBeginRenderPass(cmd, &render, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.width = static_cast<float>(gExtent.width);
    viewport.height = static_cast<float>(gExtent.height);
    viewport.minDepth = 0.0f; viewport.maxDepth = 1.0f;
    VkRect2D fullScissor{}; fullScissor.extent = gExtent;
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &fullScissor);
    VkDeviceSize vertexOffset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &gSpriteVertexBuffer, &vertexOffset);
    vkCmdBindIndexBuffer(cmd, gSpriteIndexBuffer, 0, VK_INDEX_TYPE_UINT32);

    VkPipeline activePipeline = VK_NULL_HANDLE;
    for (std::size_t i = 0; i < meshCount; ++i) {
        const auto& mesh = meshes[i];
        const auto pipeline = spritePipelineForBlend(mesh.blend_src, mesh.blend_dst,
            mesh.stencil_mode, mesh.stencil_compare_op, mesh.stencil_fail_op,
            mesh.stencil_depth_fail_op, mesh.stencil_pass_op);
        if (!pipeline) {
            vkCmdEndRenderPass(cmd);
            error("mesh blend pipeline disappeared during recording", VK_ERROR_INITIALIZATION_FAILED);
            return 0;
        }
        if (pipeline != activePipeline) {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
            activePipeline = pipeline;
        }

        VkRect2D drawScissor{};
        bool skipDraw = false;
        if (mesh.scissor_enabled) {
            const std::int64_t left = std::max<std::int64_t>(0, mesh.scissor_x);
            const std::int64_t bottom = std::max<std::int64_t>(0, mesh.scissor_y);
            const std::int64_t right = std::min<std::int64_t>(gExtent.width,
                static_cast<std::int64_t>(mesh.scissor_x) + mesh.scissor_width);
            const std::int64_t topGl = std::min<std::int64_t>(gExtent.height,
                static_cast<std::int64_t>(mesh.scissor_y) + mesh.scissor_height);
            const std::int64_t clampedLeft = std::min<std::int64_t>(left, gExtent.width);
            const std::int64_t clampedBottom = std::min<std::int64_t>(bottom, gExtent.height);
            if (mesh.scissor_width <= 0 || mesh.scissor_height <= 0 ||
                right <= clampedLeft || topGl <= clampedBottom) {
                skipDraw = true;
            } else {
                drawScissor.offset.x = static_cast<std::int32_t>(clampedLeft);
                drawScissor.offset.y = static_cast<std::int32_t>(gExtent.height - topGl);
                drawScissor.extent.width = static_cast<std::uint32_t>(right - clampedLeft);
                drawScissor.extent.height = static_cast<std::uint32_t>(topGl - clampedBottom);
            }
        } else {
            drawScissor.extent = gExtent;
        }
        if (!skipDraw) vkCmdSetScissor(cmd, 0, 1, &drawScissor);
        if (mesh.stencil_mode != 0u) {
            vkCmdSetStencilReference(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, mesh.stencil_reference);
            vkCmdSetStencilCompareMask(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, mesh.stencil_compare_mask);
            vkCmdSetStencilWriteMask(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, mesh.stencil_write_mask);
        }
        if (skipDraw) continue;
        const auto& texture = gTextures.find(mesh.texture_generation)->second;
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, gSpritePipelineLayout,
            0, 1, &texture.descriptor, 0, nullptr);
        vkCmdDrawIndexed(cmd, mesh.index_count, 1, mesh.first_index, 0, 0);
    }
    vkCmdEndRenderPass(cmd);
    result = vkEndCommandBuffer(cmd);
    if (result != VK_SUCCESS) { error("vkEndCommandBuffer(mesh)", result); return 0; }

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1; submit.pWaitSemaphores = &gAcquire;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1; submit.pCommandBuffers = &cmd;
    submit.signalSemaphoreCount = 1; submit.pSignalSemaphores = &gCompletePerImage[imageIndex];
    result = vkResetFences(gDevice, 1, &gFence);
    if (result != VK_SUCCESS) { error("vkResetFences(mesh)", result); return 0; }
    result = vkQueueSubmit(gQueue, 1, &submit, gFence);
    if (result != VK_SUCCESS) { error("vkQueueSubmit(mesh)", result); return 0; }

    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1; present.pWaitSemaphores = &gCompletePerImage[imageIndex];
    present.swapchainCount = 1; present.pSwapchains = &gSwapchain; present.pImageIndices = &imageIndex;
    result = vkQueuePresentKHR(gQueue, &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchainAfterOutOfDate("mesh present");
        return 0;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        error("vkQueuePresentKHR(mesh)", result); return 0;
    }
    gDiag.flags |= FALKANA_VK_FRAME_PRESENTED;
    return 1;
}

extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_create_render_target_v1(
    std::uint64_t generation, std::uint32_t width, std::uint32_t height) {
    std::lock_guard<std::mutex> lock(gMutex);
    return createVulkanRenderTarget(generation, width, height);
}
extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_render_to_target_v1(
    std::uint64_t generation, const FalkanaVkSpriteV1* draws, std::size_t drawCount) {
    std::lock_guard<std::mutex> lock(gMutex);
    return renderVulkanDrawsToTarget(generation, draws, drawCount);
}
extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_destroy_render_target_v1(
    std::uint64_t generation) {
    std::lock_guard<std::mutex> lock(gMutex);
    auto target = gRenderTargets.find(generation);
    auto texture = gTextures.find(generation);
    if (!gDevice || target == gRenderTargets.end() || texture == gTextures.end()) return 0;
    if (vkDeviceWaitIdle(gDevice) != VK_SUCCESS) return 0;
    if (target->second.framebuffer) vkDestroyFramebuffer(gDevice, target->second.framebuffer, nullptr);
    if (target->second.stencil.view) vkDestroyImageView(gDevice, target->second.stencil.view, nullptr);
    if (target->second.stencil.image) vkDestroyImage(gDevice, target->second.stencil.image, nullptr);
    if (target->second.stencil.memory) vkFreeMemory(gDevice, target->second.stencil.memory, nullptr);
    if (texture->second.sampler) vkDestroySampler(gDevice, texture->second.sampler, nullptr);
    if (texture->second.view) vkDestroyImageView(gDevice, texture->second.view, nullptr);
    if (texture->second.image) vkDestroyImage(gDevice, texture->second.image, nullptr);
    if (texture->second.memory) vkFreeMemory(gDevice, texture->second.memory, nullptr);
    gRenderTargets.erase(target); gTextures.erase(texture);
    return 1;
}

extern "C" __attribute__((visibility("default"))) int falkana_vk_backend_upload_rgba8_texture_v1(std::uint64_t generation,std::uint32_t width,std::uint32_t height,const void* pixels,std::size_t byteCount){std::lock_guard<std::mutex> lock(gMutex);return uploadRgba8Texture(generation,width,height,pixels,byteCount)?1:0;}
