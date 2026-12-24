#pragma once

#include "axmol/rhi/Buffer.h"
#include "axmol/rhi/GraphicsDevice.h"
#include "axmol/rhi/Texture.h"

#include <cstddef>
#include <cstdint>
#include <vector>
#include <mutex>
#include <unordered_map>

namespace falkana::engine {

// Owns original-GD numeric resource names and the corresponding Axmol RHI
// objects. With Falkana's Android build forced to AX_ENABLE_VK, these RHI
// objects are allocated by Axmol's Vulkan backend, not by GLES.
class Gd22081VulkanResourceStore final {
public:
    Gd22081VulkanResourceStore() = default;
    ~Gd22081VulkanResourceStore();

    Gd22081VulkanResourceStore(const Gd22081VulkanResourceStore&) = delete;
    Gd22081VulkanResourceStore& operator=(const Gd22081VulkanResourceStore&) = delete;

    bool createBuffer(std::uint32_t name, std::size_t size, ax::rhi::BufferType type,
                      ax::rhi::BufferUsage usage, const void* initialData = nullptr);
    bool replaceBufferData(std::uint32_t name, std::size_t size, const void* data);
    bool updateBufferSubData(std::uint32_t name, std::size_t offset,
                             std::size_t size, const void* data);
    bool deleteBuffer(std::uint32_t name);
    ax::rhi::Buffer* findBuffer(std::uint32_t name) const;
    bool copyBufferBytes(std::uint32_t name, std::size_t offset, std::size_t size,
                         std::vector<std::byte>& output) const;

    bool createTexture(std::uint32_t name, const ax::rhi::TextureDesc& desc);
    bool updateTexture(std::uint32_t name, const void* data, int width, int height,
                       int level = 0, int layer = 0);
    bool updateCompressedTexture(std::uint32_t name, const void* data,
                                 int width, int height, std::size_t dataSize,
                                 int level = 0, int layer = 0);
    bool updateTextureSampler(std::uint32_t name, const ax::rhi::SamplerDesc& desc);
    bool deleteTexture(std::uint32_t name);
    ax::rhi::Texture* findTexture(std::uint32_t name) const;

    // Exercises real Axmol Vulkan buffer/texture allocation, upload and release.
    bool runSmokeTest();

    void clear();
    std::size_t bufferCount() const;
    std::size_t textureCount() const;

private:
    static ax::rhi::GraphicsDevice* activeVulkanDevice();

    mutable std::mutex mutex_;
    std::unordered_map<std::uint32_t, ax::rhi::Buffer*> buffers_;
    std::unordered_map<std::uint32_t, ax::rhi::BufferType> bufferTypes_;
    std::unordered_map<std::uint32_t, ax::rhi::BufferUsage> bufferUsages_;
    std::unordered_map<std::uint32_t, std::vector<std::byte>> bufferShadows_;
    std::unordered_map<std::uint32_t, ax::rhi::Texture*> textures_;
};

} // namespace falkana::engine
