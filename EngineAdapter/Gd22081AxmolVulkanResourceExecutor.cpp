#include "Gd22081AxmolVulkanResourceExecutor.h"
#include "Gd22081GlesTextureTranslator.h"
#include "axmol/rhi/DepthStencilState.h"
#include "axmol/rhi/RenderPassDesc.h"
#include <cstring>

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
    ax::rhi::GraphicsContext& context, ax::rhi::RenderTarget* target,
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
        desc.pixelFormat = command.args[5] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaRgba8
            ? ax::rhi::PixelFormat::RGBA8
            : static_cast<ax::rhi::PixelFormat>(command.args[5]);
        desc.textureUsage = command.args[6] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaReadOnly
            ? ax::rhi::TextureUsage::READ
            : static_cast<ax::rhi::TextureUsage>(command.args[6]);
        desc.textureType = command.args[7] == falkana::gd22081::Gd22081GlesTextureTranslator::FalkanaTexture2D
            ? ax::rhi::TextureType::TEXTURE_2D
            : static_cast<ax::rhi::TextureType>(command.args[7]);
        return store_.createTexture(command.object, desc);
    }

    case GraphicsCommandType::DeleteTexture:
        return store_.deleteTexture(command.object);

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
            return true;
        }
        auto artifact = programs_.linkedProgramArtifact(command.object);
        if (!artifact) return false;
        auto* state = static_cast<ax::ProgramState*>(artifact.get());
        if (!state || !state->getProgram() || !state->getProgram()->isValid())
            return false;
        activeProgramState_ = std::shared_ptr<ax::ProgramState>(
            std::move(artifact), state);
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
        // Do not report success for shader, pipeline, framebuffer, draw,
        // vertex-input, unsupported raster-state or query operations until their complete semantics
        // are implemented. The bridge will retain this command and its tail.
        return false;
    }
}

} // namespace falkana::engine
