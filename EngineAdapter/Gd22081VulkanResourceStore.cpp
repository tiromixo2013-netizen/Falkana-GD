#include "Gd22081VulkanResourceStore.h"

#include "axmol/rhi/GraphicsCore.h"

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
    }
    resource->release();
    return true;
}

ax::rhi::Buffer* Gd22081VulkanResourceStore::findBuffer(std::uint32_t name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = buffers_.find(name);
    return it == buffers_.end() ? nullptr : it->second;
}

bool Gd22081VulkanResourceStore::createTexture(
    std::uint32_t name, const ax::rhi::TextureDesc& desc) {
    if (name == 0 || desc.width == 0 || desc.height == 0 ||
        desc.depth == 0 || desc.arraySize == 0 || desc.mipLevels == 0)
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
        level >= it->second->getMipLevels() || layer >= it->second->getArraySize())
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
        level >= it->second->getMipLevels() || layer >= it->second->getArraySize())
        return false;
    it->second->updateCompressedData(data, width, height, dataSize, level, layer);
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

void Gd22081VulkanResourceStore::clear() {
    std::unordered_map<std::uint32_t, ax::rhi::Buffer*> buffers;
    std::unordered_map<std::uint32_t, ax::rhi::Texture*> textures;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        buffers.swap(buffers_);
        textures.swap(textures_);
        bufferTypes_.clear();
        bufferUsages_.clear();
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
