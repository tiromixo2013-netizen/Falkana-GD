#include "Gd22081VulkanResourceStore.h"

#include "axmol/rhi/GraphicsCore.h"
#include <cstring>
#include <new>

namespace falkana::engine {

Gd22081VulkanResourceStore::~Gd22081VulkanResourceStore() {
    clear();
}

ax::rhi::GraphicsDevice* Gd22081VulkanResourceStore::activeVulkanDevice() {
    if (!ax::rhi::GraphicsCore::isVulkan())
        return nullptr;
    return ax::rhi::GraphicsCore::device();
}

bool Gd22081VulkanResourceStore::createBuffer(
    std::uint32_t name, std::size_t size, ax::rhi::BufferType type,
    ax::rhi::BufferUsage usage, const void* initialData) {
    if (name == 0 || size == 0)
        return false;
    auto* device = activeVulkanDevice();
    if (!device)
        return false;

    auto* created = device->createBuffer(size, type, usage, initialData);
    if (!created)
        return false;

    std::vector<std::byte> shadow;
    try {
        shadow.resize(size);
        if (initialData) std::memcpy(shadow.data(), initialData, size);
    } catch (const std::bad_alloc&) {
        created->release();
        return false;
    }
    ax::rhi::Buffer* previous = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = buffers_.find(name);
        if (it != buffers_.end()) {
            previous = it->second;
            it->second = created;
        } else {
            buffers_.emplace(name, created);
        }
        bufferTypes_[name] = type;
        bufferUsages_[name] = usage;
        bufferShadows_[name] = std::move(shadow);
    }
    if (previous)
        previous->release();
    return true;
}

bool Gd22081VulkanResourceStore::replaceBufferData(
    std::uint32_t name, std::size_t size, const void* data) {
    if (name == 0 || size == 0)
        return false;
    ax::rhi::BufferType type = ax::rhi::BufferType::VERTEX;
    ax::rhi::BufferUsage usage = ax::rhi::BufferUsage::DYNAMIC;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = buffers_.find(name);
        if (it == buffers_.end())
            return false;
        // Buffer metadata is tracked from creation by the RHI object. The
        // replacement preserves the original binding class and usage below.
        type = bufferTypes_.at(name);
        usage = bufferUsages_.at(name);
    }
    return createBuffer(name, size, type, usage, data);
}

bool Gd22081VulkanResourceStore::updateBufferSubData(
    std::uint32_t name, std::size_t offset, std::size_t size, const void* data) {
    if (name == 0 || size == 0 || !data)
        return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = buffers_.find(name);
    if (it == buffers_.end() || offset > it->second->getSize() ||
        size > it->second->getSize() - offset)
        return false;
    it->second->updateSubData(data, offset, size);
    auto shadow = bufferShadows_.find(name);
    if (shadow == bufferShadows_.end() || offset > shadow->second.size() ||
        size > shadow->second.size() - offset)
        return false;
    std::memcpy(shadow->second.data() + offset, data, size);
    return true;
}

bool Gd22081VulkanResourceStore::deleteBuffer(std::uint32_t name) {
    if (name == 0)
        return true;
    ax::rhi::Buffer* resource = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = buffers_.find(name);
        if (it == buffers_.end())
            return true;
        resource = it->second;
        buffers_.erase(it);
        bufferTypes_.erase(name);
        bufferUsages_.erase(name);
        bufferShadows_.erase(name);
    }
    resource->release();
    return true;
}

ax::rhi::Buffer* Gd22081VulkanResourceStore::findBuffer(std::uint32_t name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = buffers_.find(name);
    return it == buffers_.end() ? nullptr : it->second;
}

bool Gd22081VulkanResourceStore::copyBufferBytes(
    std::uint32_t name, std::size_t offset, std::size_t size,
    std::vector<std::byte>& output) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = bufferShadows_.find(name);
    if (it == bufferShadows_.end() || offset > it->second.size() ||
        size > it->second.size() - offset)
        return false;
    try {
        output.assign(it->second.begin() + static_cast<std::ptrdiff_t>(offset),
                      it->second.begin() + static_cast<std::ptrdiff_t>(offset + size));
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool Gd22081VulkanResourceStore::createTexture(
    std::uint32_t name, const ax::rhi::TextureDesc& desc) {
    if (name == 0 || desc.width == 0 || desc.height == 0 ||
        desc.depth == 0 || desc.arraySize == 0)
        return false;
    auto* device = activeVulkanDevice();
    if (!device)
        return false;

    auto* created = device->createTexture(desc);
    if (!created)
        return false;
    created->updateSamplerDesc(desc.samplerDesc);

    ax::rhi::Texture* previous = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = textures_.find(name);
        if (it != textures_.end()) {
            previous = it->second;
            it->second = created;
        } else {
            textures_.emplace(name, created);
        }
    }
    if (previous)
        previous->release();
    return true;
}

bool Gd22081VulkanResourceStore::updateTexture(
    std::uint32_t name, const void* data, int width, int height, int level, int layer) {
    if (name == 0 || !data || width <= 0 || height <= 0 || level < 0 || layer < 0)
        return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = textures_.find(name);
    if (it == textures_.end())
        return false;
    if (width > it->second->getWidth() || height > it->second->getHeight() ||
        (it->second->getMipLevels() > 0 && level >= it->second->getMipLevels()) ||
        layer >= it->second->getArraySize())
        return false;
    it->second->updateData(data, width, height, level, layer);
    return true;
}

bool Gd22081VulkanResourceStore::updateCompressedTexture(
    std::uint32_t name, const void* data, int width, int height,
    std::size_t dataSize, int level, int layer) {
    if (name == 0 || !data || dataSize == 0 || width <= 0 || height <= 0 ||
        level < 0 || layer < 0)
        return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = textures_.find(name);
    if (it == textures_.end())
        return false;
    if (width > it->second->getWidth() || height > it->second->getHeight() ||
        (it->second->getMipLevels() > 0 && level >= it->second->getMipLevels()) ||
        layer >= it->second->getArraySize())
        return false;
    it->second->updateCompressedData(data, width, height, dataSize, level, layer);
    return true;
}

bool Gd22081VulkanResourceStore::updateTextureSampler(
    std::uint32_t name, const ax::rhi::SamplerDesc& desc) {
    if (name == 0) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = textures_.find(name);
    if (it == textures_.end()) return false;
    it->second->updateSamplerDesc(desc);
    return true;
}

bool Gd22081VulkanResourceStore::deleteTexture(std::uint32_t name) {
    if (name == 0)
        return true;
    ax::rhi::Texture* resource = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = textures_.find(name);
        if (it == textures_.end())
            return true;
        resource = it->second;
        textures_.erase(it);
    }
    resource->release();
    return true;
}

ax::rhi::Texture* Gd22081VulkanResourceStore::findTexture(std::uint32_t name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = textures_.find(name);
    return it == textures_.end() ? nullptr : it->second;
}


bool Gd22081VulkanResourceStore::runSmokeTest() {
    if (!activeVulkanDevice())
        return false;

    constexpr std::uint32_t bufferName = 0xFFFFFFFEu;
    constexpr std::uint32_t textureName = 0xFFFFFFFDu;
    const std::uint32_t initialBuffer[4] = {1u, 2u, 3u, 4u};
    const std::uint32_t updatedBuffer = 0xA5A5A5A5u;
    const std::uint8_t pixels[16] = {
        255, 0, 0, 255, 0, 255, 0, 255,
        0, 0, 255, 255, 255, 255, 255, 255
    };

    bool ok = createBuffer(bufferName, sizeof(initialBuffer),
                           ax::rhi::BufferType::VERTEX,
                           ax::rhi::BufferUsage::DYNAMIC, initialBuffer);
    if (ok)
        ok = updateBufferSubData(bufferName, sizeof(std::uint32_t),
                                 sizeof(updatedBuffer), &updatedBuffer);

    ax::rhi::TextureDesc desc{};
    desc.width = 2;
    desc.height = 2;
    desc.depth = 1;
    desc.arraySize = 1;
    desc.mipLevels = 1;
    desc.textureType = ax::rhi::TextureType::TEXTURE_2D;
    desc.pixelFormat = ax::rhi::PixelFormat::RGBA8;
    desc.textureUsage = ax::rhi::TextureUsage::READ;
    if (ok)
        ok = createTexture(textureName, desc);
    if (ok)
        ok = updateTexture(textureName, pixels, 2, 2, 0, 0);

    const bool bufferRemoved = deleteBuffer(bufferName);
    const bool textureRemoved = deleteTexture(textureName);
    return ok && bufferRemoved && textureRemoved &&
           findBuffer(bufferName) == nullptr && findTexture(textureName) == nullptr;
}

void Gd22081VulkanResourceStore::clear() {
    std::unordered_map<std::uint32_t, ax::rhi::Buffer*> buffers;
    std::unordered_map<std::uint32_t, ax::rhi::Texture*> textures;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        buffers.swap(buffers_);
        textures.swap(textures_);
        bufferTypes_.clear();
        bufferUsages_.clear();
        bufferShadows_.clear();
    }
    for (auto& [name, resource] : buffers)
        if (resource) resource->release();
    for (auto& [name, resource] : textures)
        if (resource) resource->release();
}

std::size_t Gd22081VulkanResourceStore::bufferCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffers_.size();
}

std::size_t Gd22081VulkanResourceStore::textureCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return textures_.size();
}

} // namespace falkana::engine
