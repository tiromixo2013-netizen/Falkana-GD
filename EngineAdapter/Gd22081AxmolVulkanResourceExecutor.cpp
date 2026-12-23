#include "Gd22081AxmolVulkanResourceExecutor.h"
#include "Gd22081GlesTextureTranslator.h"
#include "Gd22081GlesVertexFormat.h"
#include "axmol/rhi/DepthStencilState.h"
#include "axmol/rhi/RenderPassDesc.h"
#include "axmol/rhi/PipelineDesc.h"
#include "axmol/rhi/GraphicsCore.h"
#include "axmol/rhi/GraphicsDevice.h"
#include "axmol/rhi/VertexLayout.h"
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>

#include <limits>
#include <new>

namespace falkana::engine {
namespace {
bool decodePrimitive(std::uint32_t mode, ax::rhi::PrimitiveType& out) {
    switch (mode) {
    case 0x0000: out = ax::rhi::PrimitiveType::POINT; return true;
    case 0x0001: out = ax::rhi::PrimitiveType::LINE; return true;
    case 0x0002: out = ax::rhi::PrimitiveType::LINE_LOOP; return true;
    case 0x0003: out = ax::rhi::PrimitiveType::LINE_STRIP; return true;
    case 0x0004: out = ax::rhi::PrimitiveType::TRIANGLE; return true;
    case 0x0005: out = ax::rhi::PrimitiveType::TRIANGLE_STRIP; return true;
    default: return false; // GLES TRIANGLE_FAN has no equivalent Axmol primitive.
    }
}

bool readVertexScalar(const std::byte* source, std::uint32_t type,
                      bool normalized, float& value) {
    return falkana::gd22081::Gd22081GlesVertexFormat::decodeScalar(
        source, type, normalized, value);
}

bool buildNativeVertexLayout(const ax::ProgramState& state,
                              const falkana::gd22081::GraphicsCommand& command,
                              ax::rhi::VertexLayoutDesc& layoutDesc,
                              std::uint32_t& bufferName,
                              std::size_t maxVertex,
                              std::size_t& requiredBytes) {
    const auto& inputs = state.getProgram()->getActiveVertexInputs();
    if (inputs.empty() || command.vertexAttributeCount == 0) return false;
    std::uint32_t commonStride = 0;
    bufferName = 0;
    requiredBytes = 0;
    layoutDesc.startLayout(inputs.size());
    for (const auto& [semantic, input] : inputs) {
        (void)semantic;
        if (input.location < 0 || static_cast<std::uint32_t>(input.location) >= command.vertexAttributeCount)
            return false;
        const auto& attr = command.vertexAttributes[static_cast<std::size_t>(input.location)];
        if (!attr.defined || !attr.enabled || attr.buffer == 0) return false;
        ax::rhi::VertexElementType format{};
        std::size_t elementBytes = 0;
        if (attr.type == 0x1406) {
            switch (attr.size) {
            case 1: format = ax::rhi::VertexElementType::FLOAT; elementBytes = 4; break;
            case 2: format = ax::rhi::VertexElementType::FLOAT2; elementBytes = 8; break;
            case 3: format = ax::rhi::VertexElementType::FLOAT3; elementBytes = 12; break;
            case 4: format = ax::rhi::VertexElementType::FLOAT4; elementBytes = 16; break;
            default: return false;
            }
        } else if (attr.type == 0x1401 && attr.size == 4) {
            format = ax::rhi::VertexElementType::UBYTE4;
            elementBytes = 4;
        } else return false;
        const auto stride = attr.stride ? attr.stride : static_cast<std::uint32_t>(elementBytes);
        if ((commonStride && commonStride != stride) ||
            (bufferName && bufferName != attr.buffer) || stride < elementBytes)
            return false;
        commonStride = stride;
        bufferName = attr.buffer;
        if (attr.byteOffset > std::numeric_limits<std::size_t>::max() - elementBytes ||
            maxVertex > (std::numeric_limits<std::size_t>::max() - attr.byteOffset - elementBytes) / stride)
            return false;
        requiredBytes = (std::max)(requiredBytes, attr.byteOffset + maxVertex * stride + elementBytes);
        layoutDesc.addAttrib(&input, format, attr.byteOffset, attr.normalized, 0);
    }
    layoutDesc.endLayout(static_cast<int>(commonStride));
    return bufferName != 0 && layoutDesc.isValid();
}

bool packVertexInput(const Gd22081VulkanResourceStore& store, const ax::ProgramState& state,
                     const falkana::gd22081::GraphicsCommand& command,
                     std::size_t maxVertex,
                     ax::rhi::VertexLayoutDesc& layoutDesc,
                     std::vector<std::byte>& packed) {
    const auto& inputs = state.getProgram()->getActiveVertexInputs();
    if (inputs.empty() || command.vertexAttributeCount == 0 ||
        command.vertexAttributeCount > command.vertexAttributes.size() ||
        maxVertex >= (1u << 22))
        return false;
    struct Source { const ax::rhi::VertexInputDesc* input; const falkana::gd22081::VertexAttributeSnapshot* attr; std::size_t scalarBytes; std::size_t stride; std::size_t packedOffset; };
    std::vector<Source> sources;
    std::size_t packedStride = 0;
    try { sources.reserve(inputs.size()); } catch (const std::bad_alloc&) { return false; }
    for (const auto& [semantic, input] : inputs) {
        (void)semantic;
        if (input.location < 0 || static_cast<std::uint32_t>(input.location) >= command.vertexAttributeCount)
            return false;
        const auto& attr = command.vertexAttributes[static_cast<std::size_t>(input.location)];
        if (!attr.defined || !attr.enabled || attr.buffer == 0 || attr.size < 1 || attr.size > 4)
            return false;
        std::size_t scalarBytes = 0;
        switch (attr.type) {
        case 0x1400: case 0x1401: scalarBytes = 1; break;
        case 0x1402: case 0x1403: scalarBytes = 2; break;
        case 0x1406: case 0x140C: scalarBytes = 4; break;
        default: return false;
        }
        const auto elementBytes = scalarBytes * attr.size;
        const auto stride = attr.stride ? attr.stride : elementBytes;
        if (stride < elementBytes || attr.byteOffset > std::numeric_limits<std::size_t>::max() - elementBytes ||
            maxVertex > (std::numeric_limits<std::size_t>::max() - attr.byteOffset - elementBytes) / stride)
            return false;
        if (packedStride > std::numeric_limits<std::size_t>::max() - attr.size * sizeof(float))
            return false;
        sources.push_back({&input, &attr, scalarBytes, stride, packedStride});
        packedStride += attr.size * sizeof(float);
    }
    if (packedStride == 0 || maxVertex + 1 > std::numeric_limits<std::size_t>::max() / packedStride)
        return false;
    const auto vertexCount = maxVertex + 1;
    const auto totalBytes = vertexCount * packedStride;
    if (totalBytes > 256u * 1024u * 1024u) return false;
    try { packed.assign(totalBytes, std::byte{0}); } catch (const std::bad_alloc&) { return false; }

    for (const auto& source : sources) {
        const auto elementBytes = source.scalarBytes * source.attr->size;
        std::vector<std::byte> raw;
        // Pull the complete strided range in one operation; each source attribute
        // may refer to a different GLES buffer object.
        const auto rangeBytes = maxVertex * source.stride + elementBytes;
        if (!store.copyBufferBytes(source.attr->buffer, source.attr->byteOffset, rangeBytes, raw)) return false;
        for (std::size_t vertex = 0; vertex < vertexCount; ++vertex) {
            const auto* inputBytes = raw.data() + vertex * source.stride;
            auto* output = reinterpret_cast<float*>(packed.data() + vertex * packedStride + source.packedOffset);
            for (std::uint32_t component = 0; component < source.attr->size; ++component) {
                if (!readVertexScalar(inputBytes + component * source.scalarBytes,
                                      source.attr->type, source.attr->normalized, output[component]))
                    return false;
            }
        }
    }
    layoutDesc.startLayout(inputs.size());
    for (const auto& source : sources) {
        ax::rhi::VertexElementType format = ax::rhi::VertexElementType::FLOAT;
        switch (source.attr->size) {
        case 2: format = ax::rhi::VertexElementType::FLOAT2; break;
        case 3: format = ax::rhi::VertexElementType::FLOAT3; break;
        case 4: format = ax::rhi::VertexElementType::FLOAT4; break;
        default: break;
        }
        layoutDesc.addAttrib(source.input, format, source.packedOffset, false, 0);
    }
    layoutDesc.endLayout(static_cast<int>(packedStride));
    return layoutDesc.isValid();
}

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

Gd22081AxmolVulkanResourceExecutor::~Gd22081AxmolVulkanResourceExecutor() {
    for (auto& [name, state] : framebuffers_)
        if (state.target) state.target->release();
    framebuffers_.clear();
    for (auto* target : retiredRenderTargets_) if (target) target->release();
    retiredRenderTargets_.clear();
    for (auto& [name, texture] : renderbuffers_)
        if (texture) texture->release();
    renderbuffers_.clear();
}

bool Gd22081AxmolVulkanResourceExecutor::rebuildFramebuffer(std::uint32_t name) {
    auto it = framebuffers_.find(name);
    if (it == framebuffers_.end()) return false;
    auto& state = it->second;
    if (state.target) {
        retiredRenderTargets_.push_back(state.target);
        state.target = nullptr;
    }
    if (!state.color && !state.depthStencil) return true;
    if (state.color && state.depthStencil &&
        (state.color->getWidth() != state.depthStencil->getWidth() ||
         state.color->getHeight() != state.depthStencil->getHeight()))
        return true; // Keep the FBO incomplete; the GLES front-end rejects draws.
    if (state.color && (state.color->getPixelFormat() == ax::rhi::PixelFormat::D24S8 ||
        state.color->getPixelFormat() == ax::rhi::PixelFormat::ETC1 ||
        state.color->getPixelFormat() == ax::rhi::PixelFormat::ETC2_RGB ||
        state.color->getPixelFormat() == ax::rhi::PixelFormat::ETC2_RGBA))
        return true;
    if (state.depthStencil && state.depthStencil->getPixelFormat() != ax::rhi::PixelFormat::D24S8)
        return true;
    auto* device = ax::GraphicsCore::device();
    if (!device || !ax::GraphicsCore::isVulkan()) return false;
    state.target = device->createRenderTarget(state.color, state.depthStencil);
    return state.target != nullptr;
}

bool Gd22081AxmolVulkanResourceExecutor::encodeVulkan(
    ax::rhi::GraphicsContext& context, ax::rhi::RenderTarget* target,
    const falkana::gd22081::GraphicsCommand& command) {
    using falkana::gd22081::GraphicsCommandType;
    switch (command.type) {
    case GraphicsCommandType::CreateFramebuffer:
        if (command.object == 0) return false;
        try { framebuffers_.try_emplace(command.object); } catch (const std::bad_alloc&) { return false; }
        return true;

    case GraphicsCommandType::DeleteFramebuffer: {
        const auto it = framebuffers_.find(command.object);
        if (it != framebuffers_.end()) {
            if (it->second.target) retiredRenderTargets_.push_back(it->second.target);
            framebuffers_.erase(it);
        }
        if (boundFramebuffer_ == command.object) boundFramebuffer_ = 0;
        return true;
    }

    case GraphicsCommandType::BindFramebuffer:
        if (command.object && framebuffers_.find(command.object) == framebuffers_.end()) return false;
        boundFramebuffer_ = command.object;
        return true;

    case GraphicsCommandType::CreateRenderbuffer:
        if (command.object == 0) return false;
        try { renderbuffers_.try_emplace(command.object, nullptr); } catch (const std::bad_alloc&) { return false; }
        return true;

    case GraphicsCommandType::DeleteRenderbuffer: {
        const auto it = renderbuffers_.find(command.object);
        if (it != renderbuffers_.end()) {
            auto* old = it->second;
            for (auto& [fboName, state] : framebuffers_) {
                bool changed = false;
                if (state.color == old) { state.color = nullptr; changed = true; }
                if (state.depthStencil == old) { state.depthStencil = nullptr; changed = true; }
                if (changed && !rebuildFramebuffer(fboName)) return false;
            }
            if (old) old->release();
            renderbuffers_.erase(it);
        }
        return true;
    }

    case GraphicsCommandType::AllocateRenderbuffer: {
        auto it = renderbuffers_.find(command.object);
        if (it == renderbuffers_.end() || command.args[0] == 0 || command.args[1] == 0 ||
            command.args[0] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[1] > std::numeric_limits<std::uint16_t>::max())
            return false;
        ax::rhi::PixelFormat format{};
        switch (command.target) {
        case 0x8056: format = ax::rhi::PixelFormat::RGBA4; break;
        case 0x8D62: format = ax::rhi::PixelFormat::RGB565; break;
        case 0x8057: format = ax::rhi::PixelFormat::RGB5A1; break;
        case 0x81A5: case 0x8D48: case 0x88F0: format = ax::rhi::PixelFormat::D24S8; break;
        default: return false;
        }
        auto* device = ax::GraphicsCore::device();
        if (!device || !ax::GraphicsCore::isVulkan()) return false;
        ax::rhi::TextureDesc desc{};
        desc.width = static_cast<std::uint16_t>(command.args[0]);
        desc.height = static_cast<std::uint16_t>(command.args[1]);
        desc.depth = 1;
        desc.arraySize = 1;
        desc.mipLevels = 1;
        desc.textureType = ax::rhi::TextureType::TEXTURE_2D;
        desc.pixelFormat = format;
        desc.textureUsage = ax::rhi::TextureUsage::RENDER_TARGET;
        auto* created = device->createTexture(desc);
        if (!created) return false;
        auto* previous = it->second;
        it->second = created;
        for (auto& [fboName, state] : framebuffers_) {
            bool changed = false;
            if (state.color == previous) { state.color = created; changed = true; }
            if (state.depthStencil == previous) { state.depthStencil = created; changed = true; }
            if (changed && !rebuildFramebuffer(fboName)) return false;
        }
        if (previous) previous->release();
        return true;
    }

    case GraphicsCommandType::AttachFramebufferTexture:
    case GraphicsCommandType::AttachFramebufferRenderbuffer: {
        auto fbo = framebuffers_.find(command.object);
        if (fbo == framebuffers_.end()) return false;
        if (command.type == GraphicsCommandType::AttachFramebufferTexture && command.args[1] != 0)
            return false;
        ax::rhi::Texture* texture = nullptr;
        if (command.type == GraphicsCommandType::AttachFramebufferTexture) {
            texture = command.args[0] ? store_.findTexture(static_cast<std::uint32_t>(command.args[0])) : nullptr;
            if (command.args[0] && !texture) return false;
        } else {
            const auto rb = renderbuffers_.find(static_cast<std::uint32_t>(command.args[0]));
            if (command.args[0] && (rb == renderbuffers_.end() || !rb->second)) return false;
            texture = command.args[0] ? rb->second : nullptr;
        }
        const bool colorAttachment = command.target == 0x8CE0;
        const bool depthAttachment = command.target == 0x8D00 ||
                                     command.target == 0x8D20 || command.target == 0x821A;
        if (!colorAttachment && !depthAttachment) return false;
        if (texture) {
            const bool depthFormat = texture->getPixelFormat() == ax::rhi::PixelFormat::D24S8;
            if (colorAttachment == depthFormat) return false;
        }
        if (colorAttachment) fbo->second.color = texture;
        else fbo->second.depthStencil = texture;
        return rebuildFramebuffer(command.object);
    }

    case GraphicsCommandType::CreateBuffer: {
        ax::rhi::BufferType type{};
        ax::rhi::BufferUsage usage{};
        if (!decodeBufferType(command.target, type) ||
            !decodeBufferUsage(command.args[1], usage) ||
            command.args[0] == 0 ||
            command.args[0] > std::numeric_limits<std::size_t>::max())
            return false;
        const void* initial = command.payload.empty() ? nullptr : command.payload.data();
        // Replacing an existing GL name releases its previous RHI buffer.
        // Detach it from the context first so no stale pointer survives the
        // replacement; restore the previous binding if allocation fails.
        const bool wasArrayBound = boundArrayBuffer_ == command.object;
        const bool wasElementBound = boundElementBuffer_ == command.object;
        auto* previous = store_.findBuffer(command.object);
        if (wasArrayBound) context.setVertexBuffer(nullptr);
        if (wasElementBound) context.setIndexBuffer(nullptr);
        const bool created = store_.createBuffer(command.object,
            static_cast<std::size_t>(command.args[0]), type, usage, initial);
        if (wasArrayBound)
            context.setVertexBuffer(created ? store_.findBuffer(command.object) : previous);
        if (wasElementBound)
            context.setIndexBuffer(created ? store_.findBuffer(command.object) : previous);
        return created;
    }
    case GraphicsCommandType::DeleteBuffer:
        if (boundArrayBuffer_ == command.object) {
            context.setVertexBuffer(nullptr);
            boundArrayBuffer_ = 0;
        }
        if (boundElementBuffer_ == command.object) {
            context.setIndexBuffer(nullptr);
            boundElementBuffer_ = 0;
        }
        return store_.deleteBuffer(command.object);

    case GraphicsCommandType::UploadBuffer: {
        const bool replace = command.args[0] != 0;
        bool ok = false;
        if (replace) {
            // args[1] is the GL buffer store size; an empty payload represents
            // glBufferData(..., nullptr, ...) and still allocates storage.
            if (command.args[1] > std::numeric_limits<std::size_t>::max() ||
                command.payload.size() > command.args[1])
                return false;
            // Replacement releases the old RHI object. Detach both possible
            // bindings before replacement and restore the old pointer on failure.
            const bool wasArrayBound = boundArrayBuffer_ == command.object;
            const bool wasElementBound = boundElementBuffer_ == command.object;
            auto* previous = store_.findBuffer(command.object);
            if (wasArrayBound) context.setVertexBuffer(nullptr);
            if (wasElementBound) context.setIndexBuffer(nullptr);
            ok = store_.replaceBufferData(command.object,
                static_cast<std::size_t>(command.args[1]),
                command.payload.empty() ? nullptr : command.payload.data());
            if (wasArrayBound)
                context.setVertexBuffer(ok ? store_.findBuffer(command.object) : previous);
            if (wasElementBound)
                context.setIndexBuffer(ok ? store_.findBuffer(command.object) : previous);
        } else {
            ok = store_.updateBufferSubData(command.object, command.byteOffset,
                                            command.payload.size(), command.payload.data());
        }
        return ok;
    }

    case GraphicsCommandType::BindArrayBuffer:
        if (command.object != 0 && !store_.findBuffer(command.object))
            return false;
        context.setVertexBuffer(store_.findBuffer(command.object));
        boundArrayBuffer_ = command.object;
        return true;

    case GraphicsCommandType::BindElementBuffer:
        if (command.object != 0 && !store_.findBuffer(command.object))
            return false;
        context.setIndexBuffer(store_.findBuffer(command.object));
        boundElementBuffer_ = command.object;
        return true;

    case GraphicsCommandType::CreateTexture: {
        if (command.args[0] == 0 || command.args[1] == 0 ||
            command.args[0] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[1] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[2] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[3] > std::numeric_limits<std::uint16_t>::max() ||
            command.args[4] > std::numeric_limits<std::uint16_t>::max() ||
            (command.args[5] != falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaRgba8 &&
             command.args[5] != falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaEtc1 &&
             command.args[5] != falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaEtc2Rgb &&
             command.args[5] != falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaEtc2Rgba &&
             command.args[5] >= static_cast<std::uint64_t>(ax::rhi::PixelFormat::COUNT)) ||
            (command.args[6] != falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaReadOnly &&
             command.args[6] > static_cast<std::uint64_t>(ax::rhi::TextureUsage::RENDER_TARGET)) ||
            (command.args[7] != falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaTexture2D &&
             command.args[7] > static_cast<std::uint64_t>(ax::rhi::TextureType::TEXTURE_3D)))
            return false;
        ax::rhi::TextureDesc desc{};
        desc.width = static_cast<std::uint16_t>(command.args[0]);
        desc.height = static_cast<std::uint16_t>(command.args[1]);
        desc.depth = static_cast<std::uint16_t>(command.args[2]);
        desc.mipLevels = static_cast<std::uint16_t>(command.args[3]);
        desc.arraySize = static_cast<std::uint16_t>(command.args[4]);
        if (command.args[5] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaRgba8)
            desc.pixelFormat = ax::rhi::PixelFormat::RGBA8;
        else if (command.args[5] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaEtc1)
            desc.pixelFormat = ax::rhi::PixelFormat::ETC1;
        else if (command.args[5] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaEtc2Rgb)
            desc.pixelFormat = ax::rhi::PixelFormat::ETC2_RGB;
        else if (command.args[5] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaEtc2Rgba)
            desc.pixelFormat = ax::rhi::PixelFormat::ETC2_RGBA;
        else
            desc.pixelFormat = static_cast<ax::rhi::PixelFormat>(command.args[5]);
        desc.textureUsage = command.args[6] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaReadOnly
            ? ax::rhi::TextureUsage::RENDER_TARGET
            : static_cast<ax::rhi::TextureUsage>(command.args[6]);
        desc.textureType = command.args[7] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaTexture2D
            ? ax::rhi::TextureType::TEXTURE_2D
            : static_cast<ax::rhi::TextureType>(command.args[7]);
        auto* previous = store_.findTexture(command.object);
        std::vector<std::uint32_t> colorAttachments;
        std::vector<std::uint32_t> depthAttachments;
        if (previous) {
            try {
                colorAttachments.reserve(framebuffers_.size());
                depthAttachments.reserve(framebuffers_.size());
            } catch (const std::bad_alloc&) {
                return false;
            }
            for (auto& [fboName, state] : framebuffers_) {
                bool changed = false;
                if (state.color == previous) {
                    state.color = nullptr;
                    colorAttachments.push_back(fboName);
                    changed = true;
                }
                if (state.depthStencil == previous) {
                    state.depthStencil = nullptr;
                    depthAttachments.push_back(fboName);
                    changed = true;
                }
                if (changed && !rebuildFramebuffer(fboName)) return false;
            }
        }
        if (!store_.createTexture(command.object, desc)) {
            if (previous) {
                for (auto name : colorAttachments) framebuffers_[name].color = previous;
                for (auto name : depthAttachments) framebuffers_[name].depthStencil = previous;
                for (auto name : colorAttachments) if (!rebuildFramebuffer(name)) return false;
                for (auto name : depthAttachments)
                    if (std::find(colorAttachments.begin(), colorAttachments.end(), name) == colorAttachments.end() &&
                        !rebuildFramebuffer(name)) return false;
            }
            return false;
        }
        auto* replacement = store_.findTexture(command.object);
        if (!replacement) return false;
        for (auto name : colorAttachments) framebuffers_[name].color = replacement;
        for (auto name : depthAttachments) framebuffers_[name].depthStencil = replacement;
        for (auto name : colorAttachments) if (!rebuildFramebuffer(name)) return false;
        for (auto name : depthAttachments)
            if (std::find(colorAttachments.begin(), colorAttachments.end(), name) == colorAttachments.end() &&
                !rebuildFramebuffer(name)) return false;
        return true;
    }

    case GraphicsCommandType::DeleteTexture: {
        auto* old = store_.findTexture(command.object);
        if (old) {
            for (auto& [fboName, state] : framebuffers_) {
                bool changed = false;
                if (state.color == old) { state.color = nullptr; changed = true; }
                if (state.depthStencil == old) { state.depthStencil = nullptr; changed = true; }
                if (changed && !rebuildFramebuffer(fboName)) return false;
            }
        }
        return store_.deleteTexture(command.object);
    }

    case GraphicsCommandType::SetTextureParameter: {
        if (command.args[0] > 1 || command.args[1] > 1 ||
            command.args[2] > 3 || command.args[3] > 2 || command.args[4] > 2)
            return false;
        ax::rhi::SamplerDesc sampler{};
        sampler.minFilter = static_cast<ax::rhi::SamplerFilter>(command.args[0]);
        sampler.magFilter = static_cast<ax::rhi::SamplerFilter>(command.args[1]);
        sampler.mipFilter = static_cast<ax::rhi::SamplerFilter>(command.args[2]);
        sampler.sAddressMode = static_cast<ax::rhi::SamplerAddressMode>(command.args[3]);
        sampler.tAddressMode = static_cast<ax::rhi::SamplerAddressMode>(command.args[4]);
        return store_.updateTextureSampler(command.object, sampler);
    }

    case GraphicsCommandType::UseProgram: {
        if (command.object == 0) {
            activeProgramState_.reset();
            activeProgramId_ = 0;
            return true;
        }
        auto artifact = command.retainedObject ? command.retainedObject
                                               : programs_.linkedProgramArtifact(command.object);
        if (!artifact) return false;
        auto* state = static_cast<ax::ProgramState*>(artifact.get());
        if (!state || !state->getProgram() || !state->getProgram()->isValid())
            return false;
        activeProgramState_ = std::shared_ptr<ax::ProgramState>(artifact, state);
        activeProgramId_ = command.object;
        return true;
    }

    case GraphicsCommandType::SetUniform: {
        if (!activeProgramState_ || command.object == 0 ||
            command.object != activeProgramId_ || command.payload.empty())
            return false;
        if (command.args[0] == 1) {
            const std::string_view samplerName(
                reinterpret_cast<const char*>(command.payload.data()), command.payload.size());
            const auto location = activeProgramState_->getUniformLocation(samplerName);
            if (!location || location.location != static_cast<std::int16_t>(command.first) ||
                command.args[1] >= Gd22081GlesTextureTranslator::MaximumTextureUnits)
                return false;
            samplerUnitsByProgram_[activeProgramId_][location.location] =
                static_cast<std::uint32_t>(command.args[1]);
            return true;
        }
        const auto& infos = activeProgramState_->getProgram()->getActiveUniformInfos();
        for (const auto& [key, info] : infos) {
            (void)key;
            if (info.location != static_cast<std::int16_t>(command.first))
                continue;
            if (info.offset < 0 || info.cpuOffset < 0 ||
                command.payload.size() > info.sizeBytes)
                return false;
            const auto base = static_cast<std::size_t>(info.cpuOffset) +
                              static_cast<std::size_t>(info.offset);
            const auto uniformBytes = activeProgramState_->getUniformBuffer().size();
            if (base > uniformBytes || command.payload.size() > uniformBytes - base)
                return false;
            const ax::rhi::UniformLocation location{
                info.location, info.runtimeLocation, info.offset, info.cpuOffset};
            activeProgramState_->setUniform(location, command.payload.data(), command.payload.size());
            return true;
        }
        return false;
    }

    case GraphicsCommandType::DrawArrays:
    case GraphicsCommandType::DrawElements: {
        if (!activeProgramState_ || !activeProgramState_->getProgram() ||
            !activeProgramState_->getProgram()->isValid())
            return false;
        ax::rhi::PrimitiveType primitive{};
        const bool triangleFan = command.target == 0x0006;
        if (!triangleFan && !decodePrimitive(command.target, primitive))
            return false;
        if (triangleFan) primitive = ax::rhi::PrimitiveType::TRIANGLE;
        auto* renderTarget = target ? target : context.getScreenRenderTarget();
        if (boundFramebuffer_) {
            const auto fbo = framebuffers_.find(boundFramebuffer_);
            if (fbo == framebuffers_.end() || !fbo->second.target) return false;
            renderTarget = fbo->second.target;
        }
        if (!renderTarget)
            return false;

        if (command.count == 0 || (triangleFan && command.count < 3)) return true;
        std::size_t maxVertex = command.type == GraphicsCommandType::DrawArrays
            ? static_cast<std::size_t>(command.first) + command.count - 1u : 0u;
        std::vector<std::uint32_t> convertedIndices;
        ax::rhi::IndexFormat drawIndexFormat = ax::rhi::IndexFormat::U_SHORT;
        std::size_t drawIndexCount = command.count;
        std::string indexKey;
        auto* indexBuffer = static_cast<ax::rhi::Buffer*>(nullptr);

        if (command.type == GraphicsCommandType::DrawElements) {
            if (command.object == 0 || (command.indexType != 0x1401 && command.indexType != 0x1403))
                return false;
            const std::size_t indexSize = command.indexType == 0x1401 ? 1u : 2u;
            if (command.byteOffset % indexSize != 0 ||
                command.count > std::numeric_limits<std::size_t>::max() / indexSize)
                return false;
            std::vector<std::byte> source;
            if (!store_.copyBufferBytes(command.object, command.byteOffset,
                                        static_cast<std::size_t>(command.count) * indexSize, source))
                return false;
            if (triangleFan || command.indexType == 0x1401) {
                std::uint32_t maxIndex = 0;
                if (!falkana::gd22081::Gd22081GlesIndexFormat::decode(
                        source.data(), source.size(), command.indexType, command.count, triangleFan,
                        convertedIndices, maxIndex))
                    return false;
                maxVertex = maxIndex;
                drawIndexFormat = ax::rhi::IndexFormat::U_INT;
            } else {
                for (std::uint32_t i = 0; i < command.count; ++i) {
                    std::uint16_t value{};
                    std::memcpy(&value, source.data() + i * sizeof(value), sizeof(value));
                    maxVertex = (std::max)(maxVertex, static_cast<std::size_t>(value));
                }
                indexBuffer = store_.findBuffer(command.object);
            }
        } else if (triangleFan) {
            if (command.count >= 3) {
                convertedIndices.reserve((static_cast<std::size_t>(command.count) - 2) * 3);
                for (std::uint32_t i = 1; i + 1 < command.count; ++i) {
                    convertedIndices.push_back(command.first);
                    convertedIndices.push_back(command.first + i);
                    convertedIndices.push_back(command.first + i + 1);
                }
            }
            drawIndexFormat = ax::rhi::IndexFormat::U_INT;
        }

        ax::rhi::VertexLayoutDesc vertexDesc{};
        std::uint32_t nativeBufferName = 0;
        std::size_t requiredNativeBytes = 0;
        ax::rhi::Buffer* vertexBuffer = nullptr;
        const bool nativeLayout = buildNativeVertexLayout(
            *activeProgramState_, command, vertexDesc, nativeBufferName,
            maxVertex, requiredNativeBytes);
        if (nativeLayout) {
            vertexBuffer = store_.findBuffer(nativeBufferName);
            if (!vertexBuffer || requiredNativeBytes > vertexBuffer->getSize()) return false;
        } else {
            std::vector<std::byte> packedVertexData;
            if (!packVertexInput(store_, *activeProgramState_, command, maxVertex,
                                 vertexDesc, packedVertexData))
                return false;
            const std::string vertexKey(reinterpret_cast<const char*>(packedVertexData.data()),
                                        packedVertexData.size());
            auto vertexIt = packedVertexBuffers_.find(vertexKey);
            if (vertexIt == packedVertexBuffers_.end()) {
                auto* device = ax::GraphicsCore::device();
                if (!device || !ax::GraphicsCore::isVulkan()) return false;
                auto* created = device->createBuffer(packedVertexData.size(),
                    ax::rhi::BufferType::VERTEX, ax::rhi::BufferUsage::DYNAMIC, packedVertexData.data());
                if (!created) return false;
                auto retained = std::shared_ptr<ax::rhi::Buffer>(
                    created, [](ax::rhi::Buffer* value) { value->release(); });
                vertexIt = packedVertexBuffers_.emplace(vertexKey, std::move(retained)).first;
            }
            vertexBuffer = vertexIt->second.get();
        }
        context.setVertexBuffer(vertexBuffer);

        if (!convertedIndices.empty()) {
            indexKey.assign(reinterpret_cast<const char*>(convertedIndices.data()),
                            convertedIndices.size() * sizeof(std::uint32_t));
            auto it = convertedIndexBuffers_.find(indexKey);
            if (it == convertedIndexBuffers_.end()) {
                auto* device = ax::GraphicsCore::device();
                if (!device || !ax::GraphicsCore::isVulkan()) return false;
                auto* created = device->createBuffer(indexKey.size(), ax::rhi::BufferType::INDEX,
                    ax::rhi::BufferUsage::DYNAMIC, convertedIndices.data());
                if (!created) return false;
                auto retained = std::shared_ptr<ax::rhi::Buffer>(
                    created, [](ax::rhi::Buffer* value) { value->release(); });
                it = convertedIndexBuffers_.emplace(indexKey, std::move(retained)).first;
            }
            indexBuffer = it->second.get();
            drawIndexCount = convertedIndices.size();
        }

        const auto samplerIt = samplerUnitsByProgram_.find(activeProgramId_);
        for (const auto& textureInfo : activeProgramState_->getProgram()->getActiveTextureInfos()) {
            const auto location = activeProgramState_->getUniformLocation(textureInfo.first);
            if (!location) continue;
            std::uint32_t unit = 0;
            if (samplerIt != samplerUnitsByProgram_.end()) {
                const auto unitIt = samplerIt->second.find(location.location);
                if (unitIt != samplerIt->second.end()) unit = unitIt->second;
            }
            if (unit >= command.textureUnitCount || unit >= command.textureBindings.size())
                return false;
            const auto textureName = command.textureBindings[unit];
            if (textureName == 0) {
                activeProgramState_->setTextureArray(location, std::span<ax::rhi::TextureBinding>{});
                continue;
            }
            auto* texture = store_.findTexture(textureName);
            if (!texture) return false;
            activeProgramState_->setTexture(location, static_cast<int>(unit), texture);
        }

        const auto layoutHash = vertexDesc.getHash();
        auto layoutIt = vertexLayoutCache_.find(layoutHash);
        if (layoutIt == vertexLayoutCache_.end()) {
            auto* device = ax::GraphicsCore::device();
            if (!device || !ax::GraphicsCore::isVulkan()) return false;
            auto* created = device->createVertexLayout(std::move(vertexDesc));
            if (!created) return false;
            auto retained = std::shared_ptr<ax::VertexLayout>(
                created, [](ax::VertexLayout* value) { value->release(); });
            layoutIt = vertexLayoutCache_.emplace(layoutHash, std::move(retained)).first;
        }

        ax::PipelineDesc pipeline{};
        pipeline.programState = activeProgramState_.get();
        pipeline.vertexLayout = layoutIt->second.get();
        pipeline.blendDesc = blendDesc_;
        context.updatePipelineState(renderTarget, pipeline, primitive);

        if (command.type == GraphicsCommandType::DrawArrays && !triangleFan) {
            context.drawArrays(command.first, command.count);
            return true;
        }
        if (drawIndexCount == 0) return true;
        if (!indexBuffer) return false;
        context.setIndexBuffer(indexBuffer);
        context.drawElements(drawIndexFormat, drawIndexCount,
                             command.type == GraphicsCommandType::DrawElements && convertedIndices.empty()
                                 ? command.byteOffset : 0u);
        return true;
    }

    case GraphicsCommandType::SetViewport:
        if (command.args[2] > std::numeric_limits<unsigned int>::max() ||
            command.args[3] > std::numeric_limits<unsigned int>::max()) return false;
        context.setViewport(static_cast<int>(static_cast<std::int64_t>(command.args[0])),
                            static_cast<int>(static_cast<std::int64_t>(command.args[1])),
                            static_cast<unsigned int>(command.args[2]),
                            static_cast<unsigned int>(command.args[3]));
        return true;

    case GraphicsCommandType::SetScissor:
        if (command.args[2] > std::numeric_limits<unsigned int>::max() ||
            command.args[3] > std::numeric_limits<unsigned int>::max() || command.args[4] > 1) return false;
        context.setScissorRect(command.args[4] != 0,
            static_cast<float>(static_cast<std::int64_t>(command.args[0])),
            static_cast<float>(static_cast<std::int64_t>(command.args[1])),
            static_cast<float>(command.args[2]), static_cast<float>(command.args[3]));
        return true;


    case GraphicsCommandType::SetRasterState: {
        const auto op = command.args[0];
        auto decodeCompare = [](std::uint64_t value, ax::rhi::CompareFunc& out) {
            switch (value) {
            case 0x0200: out = ax::rhi::CompareFunc::NEVER; return true;
            case 0x0201: out = ax::rhi::CompareFunc::LESS; return true;
            case 0x0202: out = ax::rhi::CompareFunc::EQUAL; return true;
            case 0x0203: out = ax::rhi::CompareFunc::LESS_EQUAL; return true;
            case 0x0204: out = ax::rhi::CompareFunc::GREATER; return true;
            case 0x0205: out = ax::rhi::CompareFunc::NOT_EQUAL; return true;
            case 0x0206: out = ax::rhi::CompareFunc::GREATER_EQUAL; return true;
            case 0x0207: out = ax::rhi::CompareFunc::ALWAYS; return true;
            default: return false;
            }
        };
        auto decodeStencil = [](std::uint64_t value, ax::rhi::StencilOp& out) {
            switch (value) {
            case 0x1E00: out = ax::rhi::StencilOp::KEEP; return true;
            case 0x0000: out = ax::rhi::StencilOp::ZERO; return true;
            case 0x1E01: out = ax::rhi::StencilOp::REPLACE; return true;
            case 0x150A: out = ax::rhi::StencilOp::INVERT; return true;
            case 0x1E02: out = ax::rhi::StencilOp::INCREMENT_CLAMP; return true;
            case 0x1E03: out = ax::rhi::StencilOp::DECREMENT_CLAMP; return true;
            default: return false;
            }
        };
        switch (op) {
        case 0: if (command.args[1]) depthStencilDesc_.addFlag(ax::rhi::DepthStencilFlags::DEPTH_TEST);
                else depthStencilDesc_.removeFlag(ax::rhi::DepthStencilFlags::DEPTH_TEST); break;
        case 1: if (!decodeCompare(command.args[1], depthStencilDesc_.depthCompareFunc)) return false; break;
        case 2: if (command.args[1]) depthStencilDesc_.addFlag(ax::rhi::DepthStencilFlags::DEPTH_WRITE);
                else depthStencilDesc_.removeFlag(ax::rhi::DepthStencilFlags::DEPTH_WRITE); break;
        case 3: if (command.args[1]) depthStencilDesc_.addFlag(ax::rhi::DepthStencilFlags::STENCIL_TEST);
                else depthStencilDesc_.removeFlag(ax::rhi::DepthStencilFlags::STENCIL_TEST); break;
        case 4: {
            ax::rhi::CompareFunc compare{};
            if (!decodeCompare(command.args[1], compare)) return false;
            auto& face = depthStencilDesc_.frontFaceStencil;
            face.stencilCompareFunc = compare;
            face.readMask = static_cast<unsigned int>(command.args[3]);
            context.setStencilReferenceValue(static_cast<std::uint32_t>(command.args[2]));
            depthStencilDesc_.backFaceStencil = face;
            break;
        }
        case 5:
            depthStencilDesc_.frontFaceStencil.writeMask = static_cast<unsigned int>(command.args[1]);
            depthStencilDesc_.backFaceStencil.writeMask = static_cast<unsigned int>(command.args[1]);
            break;
        case 6: {
            ax::rhi::StencilOp fail{}, zfail{}, zpass{};
            if (!decodeStencil(command.args[1], fail) ||
                !decodeStencil(command.args[2], zfail) ||
                !decodeStencil(command.args[3], zpass)) return false;
            auto apply = [&](ax::rhi::StencilDesc& face) {
                face.stencilFailureOp = fail; face.depthFailureOp = zfail;
                face.depthStencilPassOp = zpass;
            };
            apply(depthStencilDesc_.frontFaceStencil);
            apply(depthStencilDesc_.backFaceStencil);
            break;
        }
        case 7:
            blendDesc_.blendEnabled = command.args[1] != 0;
            break;
        case 8: {
            auto decodeFactor = [](std::uint64_t value, ax::rhi::BlendFactor& out) {
                switch (value) {
                case 0x0000: out = ax::rhi::BlendFactor::ZERO; return true;
                case 0x0001: out = ax::rhi::BlendFactor::ONE; return true;
                case 0x0300: out = ax::rhi::BlendFactor::SRC_COLOR; return true;
                case 0x0301: out = ax::rhi::BlendFactor::ONE_MINUS_SRC_COLOR; return true;
                case 0x0302: out = ax::rhi::BlendFactor::SRC_ALPHA; return true;
                case 0x0303: out = ax::rhi::BlendFactor::ONE_MINUS_SRC_ALPHA; return true;
                case 0x0304: out = ax::rhi::BlendFactor::DST_ALPHA; return true;
                case 0x0305: out = ax::rhi::BlendFactor::ONE_MINUS_DST_ALPHA; return true;
                case 0x0306: out = ax::rhi::BlendFactor::DST_COLOR; return true;
                case 0x0307: out = ax::rhi::BlendFactor::ONE_MINUS_DST_COLOR; return true;
                case 0x0308: out = ax::rhi::BlendFactor::SRC_ALPHA_SATURATE; return true;
                case 0x8001: out = ax::rhi::BlendFactor::BLEND_COLOR; return true;
                case 0x8003: out = ax::rhi::BlendFactor::CONSTANT_ALPHA; return true;
                case 0x8004: out = ax::rhi::BlendFactor::ONE_MINUS_CONSTANT_ALPHA; return true;
                default: return false;
                }
            };
            ax::rhi::BlendFactor srcRgb{}, dstRgb{}, srcAlpha{}, dstAlpha{};
            if (!decodeFactor(command.args[1], srcRgb) ||
                !decodeFactor(command.args[2], dstRgb) ||
                !decodeFactor(command.args[3], srcAlpha) ||
                !decodeFactor(command.args[4], dstAlpha)) return false;
            blendDesc_.sourceRGBBlendFactor = srcRgb;
            blendDesc_.destinationRGBBlendFactor = dstRgb;
            blendDesc_.sourceAlphaBlendFactor = srcAlpha;
            blendDesc_.destinationAlphaBlendFactor = dstAlpha;
            break;
        }
        case 9: {
            auto decodeEquation = [](std::uint64_t value, ax::rhi::BlendOp& out) {
                switch (value) {
                case 0x8006: out = ax::rhi::BlendOp::ADD; return true;
                case 0x800A: out = ax::rhi::BlendOp::SUBTRACT; return true;
                case 0x800B: out = ax::rhi::BlendOp::REVERSE_SUBTRACT; return true;
                default: return false;
                }
            };
            if (!decodeEquation(command.args[1], blendDesc_.rgbBlendOp) ||
                !decodeEquation(command.args[2], blendDesc_.alphaBlendOp)) return false;
            break;
        }
        case 10: {
            if (command.args[1] > 1 || command.args[2] > 1 ||
                command.args[3] > 1 || command.args[4] > 1) return false;
            auto mask = ax::rhi::ColorWriteMask::NONE;
            if (command.args[1]) mask |= ax::rhi::ColorWriteMask::RED;
            if (command.args[2]) mask |= ax::rhi::ColorWriteMask::GREEN;
            if (command.args[3]) mask |= ax::rhi::ColorWriteMask::BLUE;
            if (command.args[4]) mask |= ax::rhi::ColorWriteMask::ALPHA;
            blendDesc_.writeMask = mask;
            break;
        }
        default: return false;
        }
        context.updateDepthStencilState(depthStencilDesc_);
        return true;
    }
    case GraphicsCommandType::DrawArrays:
    case GraphicsCommandType::DrawElements: {
        if (!activeProgramState_ || !activeProgramState_->getProgram() ||
            !activeProgramState_->getProgram()->isValid())
            return false;
        ax::rhi::PrimitiveType primitive{};
        const bool triangleFan = command.target == 0x0006;
        if (!triangleFan && !decodePrimitive(command.target, primitive))
            return false;
        if (triangleFan) primitive = ax::rhi::PrimitiveType::TRIANGLE;
        auto* renderTarget = target ? target : context.getScreenRenderTarget();
        if (boundFramebuffer_) {
            const auto fbo = framebuffers_.find(boundFramebuffer_);
            if (fbo == framebuffers_.end() || !fbo->second.target) return false;
            renderTarget = fbo->second.target;
        }
        if (!renderTarget)
            return false;

        if (command.count == 0 || (triangleFan && command.count < 3)) return true;
        std::size_t maxVertex = command.type == GraphicsCommandType::DrawArrays
            ? static_cast<std::size_t>(command.first) + command.count - 1u : 0u;
        std::vector<std::uint32_t> convertedIndices;
        ax::rhi::IndexFormat drawIndexFormat = ax::rhi::IndexFormat::U_SHORT;
        std::size_t drawIndexCount = command.count;
        std::string indexKey;
        auto* indexBuffer = static_cast<ax::rhi::Buffer*>(nullptr);

        if (command.type == GraphicsCommandType::DrawElements) {
            if (command.object == 0 || (command.indexType != 0x1401 && command.indexType != 0x1403))
                return false;
            const std::size_t indexSize = command.indexType == 0x1401 ? 1u : 2u;
            if (command.byteOffset % indexSize != 0 ||
                command.count > std::numeric_limits<std::size_t>::max() / indexSize)
                return false;
            std::vector<std::byte> source;
            if (!store_.copyBufferBytes(command.object, command.byteOffset,
                                        static_cast<std::size_t>(command.count) * indexSize, source))
                return false;
            if (triangleFan || command.indexType == 0x1401) {
                std::uint32_t maxIndex = 0;
                if (!falkana::gd22081::Gd22081GlesIndexFormat::decode(
                        source.data(), source.size(), command.indexType, command.count, triangleFan,
                        convertedIndices, maxIndex))
                    return false;
                maxVertex = maxIndex;
                drawIndexFormat = ax::rhi::IndexFormat::U_INT;
            } else {
                for (std::uint32_t i = 0; i < command.count; ++i) {
                    std::uint16_t value{};
                    std::memcpy(&value, source.data() + i * sizeof(value), sizeof(value));
                    maxVertex = (std::max)(maxVertex, static_cast<std::size_t>(value));
                }
                indexBuffer = store_.findBuffer(command.object);
            }
        } else if (triangleFan) {
            if (command.count >= 3) {
                convertedIndices.reserve((static_cast<std::size_t>(command.count) - 2) * 3);
                for (std::uint32_t i = 1; i + 1 < command.count; ++i) {
                    convertedIndices.push_back(command.first);
                    convertedIndices.push_back(command.first + i);
                    convertedIndices.push_back(command.first + i + 1);
                }
            }
            drawIndexFormat = ax::rhi::IndexFormat::U_INT;
        }

        ax::rhi::VertexLayoutDesc vertexDesc{};
        std::uint32_t nativeBufferName = 0;
        std::size_t requiredNativeBytes = 0;
        ax::rhi::Buffer* vertexBuffer = nullptr;
        const bool nativeLayout = buildNativeVertexLayout(
            *activeProgramState_, command, vertexDesc, nativeBufferName,
            maxVertex, requiredNativeBytes);
        if (nativeLayout) {
            vertexBuffer = store_.findBuffer(nativeBufferName);
            if (!vertexBuffer || requiredNativeBytes > vertexBuffer->getSize()) return false;
        } else {
            std::vector<std::byte> packedVertexData;
            if (!packVertexInput(store_, *activeProgramState_, command, maxVertex,
                                 vertexDesc, packedVertexData))
                return false;
            const std::string vertexKey(reinterpret_cast<const char*>(packedVertexData.data()),
                                        packedVertexData.size());
            auto vertexIt = packedVertexBuffers_.find(vertexKey);
            if (vertexIt == packedVertexBuffers_.end()) {
                auto* device = ax::GraphicsCore::device();
                if (!device || !ax::GraphicsCore::isVulkan()) return false;
                auto* created = device->createBuffer(packedVertexData.size(),
                    ax::rhi::BufferType::VERTEX, ax::rhi::BufferUsage::DYNAMIC, packedVertexData.data());
                if (!created) return false;
                auto retained = std::shared_ptr<ax::rhi::Buffer>(
                    created, [](ax::rhi::Buffer* value) { value->release(); });
                vertexIt = packedVertexBuffers_.emplace(vertexKey, std::move(retained)).first;
            }
            vertexBuffer = vertexIt->second.get();
        }
        context.setVertexBuffer(vertexBuffer);

        if (!convertedIndices.empty()) {
            indexKey.assign(reinterpret_cast<const char*>(convertedIndices.data()),
                            convertedIndices.size() * sizeof(std::uint32_t));
            auto it = convertedIndexBuffers_.find(indexKey);
            if (it == convertedIndexBuffers_.end()) {
                auto* device = ax::GraphicsCore::device();
                if (!device || !ax::GraphicsCore::isVulkan()) return false;
                auto* created = device->createBuffer(indexKey.size(), ax::rhi::BufferType::INDEX,
                    ax::rhi::BufferUsage::DYNAMIC, convertedIndices.data());
                if (!created) return false;
                auto retained = std::shared_ptr<ax::rhi::Buffer>(
                    created, [](ax::rhi::Buffer* value) { value->release(); });
                it = convertedIndexBuffers_.emplace(indexKey, std::move(retained)).first;
            }
            indexBuffer = it->second.get();
            drawIndexCount = convertedIndices.size();
        }

        const auto samplerIt = samplerUnitsByProgram_.find(activeProgramId_);
        for (const auto& textureInfo : activeProgramState_->getProgram()->getActiveTextureInfos()) {
            const auto location = activeProgramState_->getUniformLocation(textureInfo.first);
            if (!location) continue;
            std::uint32_t unit = 0;
            if (samplerIt != samplerUnitsByProgram_.end()) {
                const auto unitIt = samplerIt->second.find(location.location);
                if (unitIt != samplerIt->second.end()) unit = unitIt->second;
            }
            if (unit >= command.textureUnitCount || unit >= command.textureBindings.size())
                return false;
            const auto textureName = command.textureBindings[unit];
            if (textureName == 0) {
                activeProgramState_->setTextureArray(location, std::span<ax::rhi::TextureBinding>{});
                continue;
            }
            auto* texture = store_.findTexture(textureName);
            if (!texture) return false;
            activeProgramState_->setTexture(location, static_cast<int>(unit), texture);
        }

        const auto layoutHash = vertexDesc.getHash();
        auto layoutIt = vertexLayoutCache_.find(layoutHash);
        if (layoutIt == vertexLayoutCache_.end()) {
            auto* device = ax::GraphicsCore::device();
            if (!device || !ax::GraphicsCore::isVulkan()) return false;
            auto* created = device->createVertexLayout(std::move(vertexDesc));
            if (!created) return false;
            auto retained = std::shared_ptr<ax::VertexLayout>(
                created, [](ax::VertexLayout* value) { value->release(); });
            layoutIt = vertexLayoutCache_.emplace(layoutHash, std::move(retained)).first;
        }

        ax::PipelineDesc pipeline{};
        pipeline.programState = activeProgramState_.get();
        pipeline.vertexLayout = layoutIt->second.get();
        pipeline.blendDesc = blendDesc_;
        context.updatePipelineState(renderTarget, pipeline, primitive);

        if (command.type == GraphicsCommandType::DrawArrays && !triangleFan) {
            context.drawArrays(command.first, command.count);
            return true;
        }
        if (drawIndexCount == 0) return true;
        if (!indexBuffer) return false;
        context.setIndexBuffer(indexBuffer);
        context.drawElements(drawIndexFormat, drawIndexCount,
                             command.type == GraphicsCommandType::DrawElements && convertedIndices.empty()
                                 ? command.byteOffset : 0u);
        return true;
    }

    case GraphicsCommandType::SetViewport:
        if (command.args[2] > std::numeric_limits<unsigned int>::max() ||
            command.args[3] > std::numeric_limits<unsigned int>::max()) return false;
        context.setViewport(static_cast<int>(static_cast<std::int64_t>(command.args[0])),
                            static_cast<int>(static_cast<std::int64_t>(command.args[1])),
                            static_cast<unsigned int>(command.args[2]),
                            static_cast<unsigned int>(command.args[3]));
        return true;

    case GraphicsCommandType::SetScissor:
        if (command.args[2] > std::numeric_limits<unsigned int>::max() ||
            command.args[3] > std::numeric_limits<unsigned int>::max() || command.args[4] > 1) return false;
        context.setScissorRect(command.args[4] != 0,
            static_cast<float>(static_cast<std::int64_t>(command.args[0])),
            static_cast<float>(static_cast<std::int64_t>(command.args[1])),
            static_cast<float>(command.args[2]), static_cast<float>(command.args[3]));
        return true;


    case GraphicsCommandType::SetRasterState: {
        const auto op = command.args[0];
        auto decodeCompare = [](std::uint64_t value, ax::rhi::CompareFunc& out) {
            switch (value) {
            case 0x0200: out = ax::rhi::CompareFunc::NEVER; return true;
            case 0x0201: out = ax::rhi::CompareFunc::LESS; return true;
            case 0x0202: out = ax::rhi::CompareFunc::EQUAL; return true;
            case 0x0203: out = ax::rhi::CompareFunc::LESS_EQUAL; return true;
            case 0x0204: out = ax::rhi::CompareFunc::GREATER; return true;
            case 0x0205: out = ax::rhi::CompareFunc::NOT_EQUAL; return true;
            case 0x0206: out = ax::rhi::CompareFunc::GREATER_EQUAL; return true;
            case 0x0207: out = ax::rhi::CompareFunc::ALWAYS; return true;
            default: return false;
            }
        };
        auto decodeStencil = [](std::uint64_t value, ax::rhi::StencilOp& out) {
            switch (value) {
            case 0x1E00: out = ax::rhi::StencilOp::KEEP; return true;
            case 0x0000: out = ax::rhi::StencilOp::ZERO; return true;
            case 0x1E01: out = ax::rhi::StencilOp::REPLACE; return true;
            case 0x150A: out = ax::rhi::StencilOp::INVERT; return true;
            default: return false;
            }
        };
        switch (op) {
        case 0: if (command.args[1]) depthStencilDesc_.addFlag(ax::rhi::DepthStencilFlags::DEPTH_TEST);
                else depthStencilDesc_.removeFlag(ax::rhi::DepthStencilFlags::DEPTH_TEST); break;
        case 1: if (!decodeCompare(command.args[1], depthStencilDesc_.depthCompareFunc)) return false; break;
        case 2: if (command.args[1]) depthStencilDesc_.addFlag(ax::rhi::DepthStencilFlags::DEPTH_WRITE);
                else depthStencilDesc_.removeFlag(ax::rhi::DepthStencilFlags::DEPTH_WRITE); break;
        case 3: if (command.args[1]) depthStencilDesc_.addFlag(ax::rhi::DepthStencilFlags::STENCIL_TEST);
                else depthStencilDesc_.removeFlag(ax::rhi::DepthStencilFlags::STENCIL_TEST); break;
        case 4: {
            ax::rhi::CompareFunc compare{};
            if (!decodeCompare(command.args[1], compare)) return false;
            auto& face = depthStencilDesc_.frontFaceStencil;
            face.stencilCompareFunc = compare;
            face.readMask = static_cast<unsigned int>(command.args[3]);
            context.setStencilReferenceValue(static_cast<std::uint32_t>(command.args[2]));
            depthStencilDesc_.backFaceStencil = face;
            break;
        }
        case 5:
            depthStencilDesc_.frontFaceStencil.writeMask = static_cast<unsigned int>(command.args[1]);
            depthStencilDesc_.backFaceStencil.writeMask = static_cast<unsigned int>(command.args[1]);
            break;
        case 6: {
            ax::rhi::StencilOp fail{}, zfail{}, zpass{};
            if (!decodeStencil(command.args[1], fail) ||
                !decodeStencil(command.args[2], zfail) ||
                !decodeStencil(command.args[3], zpass)) return false;
            auto apply = [&](ax::rhi::StencilDesc& face) {
                face.stencilFailureOp = fail; face.depthFailureOp = zfail;
                face.depthStencilPassOp = zpass;
            };
            apply(depthStencilDesc_.frontFaceStencil);
            apply(depthStencilDesc_.backFaceStencil);
            break;
        }
        case 7:
            blendDesc_.blendEnabled = command.args[1] != 0;
            break;
        case 8: {
            auto decodeFactor = [](std::uint64_t value, ax::rhi::BlendFactor& out) {
                switch (value) {
                case 0x0000: out = ax::rhi::BlendFactor::ZERO; return true;
                case 0x0001: out = ax::rhi::BlendFactor::ONE; return true;
                case 0x0300: out = ax::rhi::BlendFactor::SRC_COLOR; return true;
                case 0x0301: out = ax::rhi::BlendFactor::ONE_MINUS_SRC_COLOR; return true;
                case 0x0302: out = ax::rhi::BlendFactor::SRC_ALPHA; return true;
                case 0x0303: out = ax::rhi::BlendFactor::ONE_MINUS_SRC_ALPHA; return true;
                case 0x0304: out = ax::rhi::BlendFactor::DST_ALPHA; return true;
                case 0x0305: out = ax::rhi::BlendFactor::ONE_MINUS_DST_ALPHA; return true;
                case 0x0306: out = ax::rhi::BlendFactor::DST_COLOR; return true;
                case 0x0307: out = ax::rhi::BlendFactor::ONE_MINUS_DST_COLOR; return true;
                case 0x0308: out = ax::rhi::BlendFactor::SRC_ALPHA_SATURATE; return true;
                case 0x8001: out = ax::rhi::BlendFactor::BLEND_COLOR; return true;
                case 0x8003: out = ax::rhi::BlendFactor::CONSTANT_ALPHA; return true;
                case 0x8004: out = ax::rhi::BlendFactor::ONE_MINUS_CONSTANT_ALPHA; return true;
                default: return false;
                }
            };
            ax::rhi::BlendFactor srcRgb{}, dstRgb{}, srcAlpha{}, dstAlpha{};
            if (!decodeFactor(command.args[1], srcRgb) ||
                !decodeFactor(command.args[2], dstRgb) ||
                !decodeFactor(command.args[3], srcAlpha) ||
                !decodeFactor(command.args[4], dstAlpha)) return false;
            blendDesc_.sourceRGBBlendFactor = srcRgb;
            blendDesc_.destinationRGBBlendFactor = dstRgb;
            blendDesc_.sourceAlphaBlendFactor = srcAlpha;
            blendDesc_.destinationAlphaBlendFactor = dstAlpha;
            break;
        }
        case 9: {
            auto decodeEquation = [](std::uint64_t value, ax::rhi::BlendOp& out) {
                switch (value) {
                case 0x8006: out = ax::rhi::BlendOp::ADD; return true;
                case 0x800A: out = ax::rhi::BlendOp::SUBTRACT; return true;
                case 0x800B: out = ax::rhi::BlendOp::REVERSE_SUBTRACT; return true;
                default: return false;
                }
            };
            if (!decodeEquation(command.args[1], blendDesc_.rgbBlendOp) ||
                !decodeEquation(command.args[2], blendDesc_.alphaBlendOp)) return false;
            break;
        }
        case 10: {
            if (command.args[1] > 1 || command.args[2] > 1 ||
                command.args[3] > 1 || command.args[4] > 1) return false;
            auto mask = ax::rhi::ColorWriteMask::NONE;
            if (command.args[1]) mask |= ax::rhi::ColorWriteMask::RED;
            if (command.args[2]) mask |= ax::rhi::ColorWriteMask::GREEN;
            if (command.args[3]) mask |= ax::rhi::ColorWriteMask::BLUE;
            if (command.args[4]) mask |= ax::rhi::ColorWriteMask::ALPHA;
            blendDesc_.writeMask = mask;
            break;
        }
        default: return false;
        }
        context.updateDepthStencilState(depthStencilDesc_);
        return true;
    }
    case GraphicsCommandType::Clear: {
        const auto mask = static_cast<std::uint32_t>(command.args[0]);
        constexpr std::uint32_t Color = 0x00004000, Depth = 0x00000100, Stencil = 0x00000400;
        if ((mask & ~(Color | Depth | Stencil)) != 0) return false;
        auto* renderTarget = target ? target : context.getScreenRenderTarget();
        if (boundFramebuffer_) {
            const auto fbo = framebuffers_.find(boundFramebuffer_);
            if (fbo == framebuffers_.end() || !fbo->second.target) return false;
            renderTarget = fbo->second.target;
        }
        if (!renderTarget) return false;
        ax::rhi::RenderPassDesc desc{};
        for (std::size_t i = 0; i < 4; ++i) {
            const auto bits = static_cast<std::uint32_t>(command.args[i + 1]);
            std::memcpy(&desc.clearColorValue[i], &bits, sizeof(bits));
        }
        const auto depthBits = static_cast<std::uint32_t>(command.args[5]);
        std::memcpy(&desc.clearDepthValue, &depthBits, sizeof(depthBits));
        desc.clearStencilValue = static_cast<float>(static_cast<std::int32_t>(command.args[6]));
        desc.flags.clear = ax::rhi::TargetBufferFlags::NONE;
        if (mask & Color) desc.flags.clear |= ax::rhi::TargetBufferFlags::COLOR;
        if (mask & Depth) desc.flags.clear |= ax::rhi::TargetBufferFlags::DEPTH;
        if (mask & Stencil) desc.flags.clear |= ax::rhi::TargetBufferFlags::STENCIL;
        context.beginRenderPass(renderTarget, desc);
        context.endRenderPass();
        return true;
    }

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
        // Unsupported shader operations, synchronous readback and query variants
        // remain explicit failures; the bridge retains the failed command and tail.
        return false;
    }
}

} // namespace falkana::engine
