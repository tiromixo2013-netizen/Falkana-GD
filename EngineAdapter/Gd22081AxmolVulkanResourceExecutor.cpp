#include "Gd22081AxmolVulkanResourceExecutor.h"

#include <limits>

namespace falkana::engine {
namespace {
constexpr std::uint32_t GL_ARRAY_BUFFER_VALUE = 0x8892;
constexpr std::uint32_t GL_ELEMENT_ARRAY_BUFFER_VALUE = 0x8893;
constexpr std::uint32_t GL_STATIC_DRAW_VALUE = 0x88E4;
constexpr std::uint32_t GL_DYNAMIC_DRAW_VALUE = 0x88E8;
constexpr std::uint32_t GL_STREAM_DRAW_VALUE = 0x88E0;
}

bool Gd22081AxmolVulkanResourceExecutor::decodeBufferType(
    std::uint32_t target, ax::rhi::BufferType& out) {
    if (target == GL_ARRAY_BUFFER_VALUE) {
        out = ax::rhi::BufferType::VERTEX;
        return true;
    }
    if (target == GL_ELEMENT_ARRAY_BUFFER_VALUE) {
        out = ax::rhi::BufferType::INDEX;
        return true;
    }
    return false;
}

bool Gd22081AxmolVulkanResourceExecutor::decodeBufferUsage(
    std::uint64_t usage, ax::rhi::BufferUsage& out) {
    switch (usage) {
    case GL_STATIC_DRAW_VALUE:
        out = ax::rhi::BufferUsage::STATIC;
        return true;
    case GL_DYNAMIC_DRAW_VALUE:
    case GL_STREAM_DRAW_VALUE:
        out = ax::rhi::BufferUsage::DYNAMIC;
        return true;
    default:
        return false;
    }
}

bool Gd22081AxmolVulkanResourceExecutor::encodeVulkan(
    ax::rhi::GraphicsContext& context, ax::rhi::RenderTarget*,
    const falkana::gd22081::GraphicsCommand& command) {
    using falkana::gd22081::GraphicsCommandType;
    switch (command.type) {
    case GraphicsCommandType::CreateBuffer: {
        ax::rhi::BufferType type{};
        ax::rhi::BufferUsage usage{};
        if (!decodeBufferType(command.target, type) ||
            !decodeBufferUsage(command.args[1], usage) ||
            command.args[0] == 0 ||
            command.args[0] > std::numeric_limits<std::size_t>::max())
            return false;
        const void* initial = command.payload.empty() ? nullptr : command.payload.data();
        const bool created = store_.createBuffer(command.object, static_cast<std::size_t>(command.args[0]),
                                                 type, usage, initial);
        if (created && type == ax::rhi::BufferType::VERTEX &&
            boundArrayBuffer_ == command.object)
            context.setVertexBuffer(store_.findBuffer(command.object, type));
        if (created && type == ax::rhi::BufferType::INDEX &&
            boundElementBuffer_ == command.object)
            context.setIndexBuffer(store_.findBuffer(command.object, type));
        return created;
    }
    case GraphicsCommandType::DeleteBuffer: {
        vertexInputState_.detachBuffer(command.object);
        ax::rhi::BufferType type{};
        if (!decodeBufferType(command.target, type))
            return false;
        if (type == ax::rhi::BufferType::VERTEX && boundArrayBuffer_ == command.object) {
            context.setVertexBuffer(nullptr);
            boundArrayBuffer_ = 0;
        }
        if (type == ax::rhi::BufferType::INDEX && boundElementBuffer_ == command.object) {
            context.setIndexBuffer(nullptr);
            boundElementBuffer_ = 0;
        }
        return store_.deleteBuffer(command.object, type);
    }

    case GraphicsCommandType::UploadBuffer: {
        const bool replace = command.args[0] != 0;
        bool ok = false;
        if (replace) {
            // args[1] is the GL buffer store size; an empty payload represents
            // glBufferData(..., nullptr, ...) and still allocates storage.
            if (command.args[1] > std::numeric_limits<std::size_t>::max() ||
                command.payload.size() > command.args[1])
                return false;
            ax::rhi::BufferType type{};
            ax::rhi::BufferUsage usage{};
            if (!decodeBufferType(command.target, type) ||
                !decodeBufferUsage(command.args[2], usage))
                return false;
            // createBuffer replaces an existing name atomically and also
            // supports a first store allocation if the prior RHI object is absent.
            ok = store_.createBuffer(command.object,
                static_cast<std::size_t>(command.args[1]), type, usage,
                command.payload.empty() ? nullptr : command.payload.data());
            // Replacing storage creates a new RHI object; refresh any current
            // Axmol binding so the context cannot retain the released object.
            if (ok && type == ax::rhi::BufferType::VERTEX &&
                boundArrayBuffer_ == command.object)
                context.setVertexBuffer(store_.findBuffer(command.object, type));
            if (ok && type == ax::rhi::BufferType::INDEX &&
                boundElementBuffer_ == command.object)
                context.setIndexBuffer(store_.findBuffer(command.object, type));
        } else {
            ax::rhi::BufferType type{};
            if (!decodeBufferType(command.target, type))
                return false;
            ok = store_.updateBufferSubData(command.object, type, command.byteOffset,
                                            command.payload.size(), command.payload.data());
        }
        return ok;
    }

    case GraphicsCommandType::BindArrayBuffer:
        // GL permits binding a generated buffer name before it has storage.
        // Axmol receives a null RHI binding until the first glBufferData.
        context.setVertexBuffer(store_.findBuffer(command.object, ax::rhi::BufferType::VERTEX));
        boundArrayBuffer_ = command.object;
        return true;

    case GraphicsCommandType::BindElementBuffer:
        context.setIndexBuffer(store_.findBuffer(command.object, ax::rhi::BufferType::INDEX));
        boundElementBuffer_ = command.object;
        return true;

    case GraphicsCommandType::SetVertexAttribute:
        if (command.args[0] > 1 ||
            command.args[1] > std::numeric_limits<std::uint32_t>::max() ||
            command.args[2] > std::numeric_limits<std::size_t>::max())
            return false;
        return vertexInputState_.setPointer(
            command.first, command.object, command.count, command.format,
            command.args[0] != 0,
            static_cast<std::uint32_t>(command.args[1]),
            static_cast<std::size_t>(command.args[2]));

    case GraphicsCommandType::EnableVertexAttribute:
        if (command.object > std::numeric_limits<std::uint32_t>::max())
            return false;
        return vertexInputState_.setEnabled(static_cast<std::uint32_t>(command.object), true);

    case GraphicsCommandType::DisableVertexAttribute:
        if (command.object > std::numeric_limits<std::uint32_t>::max())
            return false;
        return vertexInputState_.setEnabled(static_cast<std::uint32_t>(command.object), false);

    case GraphicsCommandType::CreateTexture: {
        if (command.args[0] == 0 || command.args[1] == 0 ||
            command.args[0] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[1] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[2] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[3] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[4] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[5] >= static_cast<std::uint64_t>(ax::rhi::PixelFormat::COUNT) ||
            command.args[6] > static_cast<std::uint64_t>(ax::rhi::TextureUsage::RENDER_TARGET) ||
            command.args[7] > static_cast<std::uint64_t>(ax::rhi::TextureType::TEXTURE_3D))
            return false;
        ax::rhi::TextureDesc desc{};
        desc.width = static_cast<std::uint16_t>(command.args[0]);
        desc.height = static_cast<std::uint16_t>(command.args[1]);
        desc.depth = static_cast<std::uint16_t>(command.args[2]);
        desc.mipLevels = static_cast<std::uint16_t>(command.args[3]);
        desc.arraySize = static_cast<std::uint16_t>(command.args[4]);
        desc.pixelFormat = static_cast<ax::rhi::PixelFormat>(command.args[5]);
        desc.textureUsage = static_cast<ax::rhi::TextureUsage>(command.args[6]);
        desc.textureType = static_cast<ax::rhi::TextureType>(command.args[7]);
        return store_.createTexture(command.object, desc);
    }

    case GraphicsCommandType::DeleteTexture:
        return store_.deleteTexture(command.object);

    case GraphicsCommandType::UploadTexture: {
        if (command.payload.empty() ||
            command.args[0] > static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ||
            command.args[1] > static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ||
            command.args[2] > static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ||
            command.args[3] > static_cast<std::uint64_t>(std::numeric_limits<int>::max()))
            return false;
        const auto width = static_cast<int>(command.args[0]);
        const auto height = static_cast<int>(command.args[1]);
        const auto level = static_cast<int>(command.args[2]);
        const auto layer = static_cast<int>(command.args[3]);
        if (command.args[4] != 0)
            return store_.updateCompressedTexture(command.object, command.payload.data(),
                width, height, command.payload.size(), level, layer);
        return store_.updateTexture(command.object, command.payload.data(),
                                    width, height, level, layer);
    }

    default:
        // Do not report success for shader, pipeline, framebuffer, draw,
        // raster-state or query operations until their complete semantics
        // are implemented. The bridge will retain this command and its tail.
        return false;
    }
}

} // namespace falkana::engine
