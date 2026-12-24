#pragma once

#include "Gd22081GraphicsBridgeRenderHook.h"
#include "Gd22081VulkanResourceStore.h"
#include "Gd22081GlesShaderProgramState.h"
#include "axmol/rhi/ProgramState.h"
#include "axmol/rhi/DepthStencilState.h"
#include "axmol/rhi/VertexLayout.h"
#include "axmol/rhi/RenderTarget.h"
#include "axmol/rhi/Texture.h"
#include <unordered_map>
#include <string>
#include <vector>

namespace falkana::engine {

// Vulkan RHI executor for the supported GLES2 resource, shader binding and draw slice.
// Uniforms, normalized vertex formats, indexed draws, primitive conversion,
// blend state and framebuffer attachments are translated into Vulkan RHI objects.
// Synchronous pixel readback and unsupported GLES query variants remain explicit failures.
class Gd22081AxmolVulkanResourceExecutor final : public Gd22081AxmolVulkanExecutor {
public:
    ~Gd22081AxmolVulkanResourceExecutor() override;

    explicit Gd22081AxmolVulkanResourceExecutor(
        Gd22081VulkanResourceStore& store,
        falkana::gd22081::Gd22081GlesShaderProgramState& programs)
        : store_(store), programs_(programs) {
            depthStencilDesc_.flags = ax::rhi::DepthStencilFlags::DEPTH_WRITE;
            depthStencilDesc_.frontFaceStencil.readMask = ~0u;
            depthStencilDesc_.frontFaceStencil.writeMask = ~0u;
            depthStencilDesc_.backFaceStencil.readMask = ~0u;
            depthStencilDesc_.backFaceStencil.writeMask = ~0u;
        }

    bool encodeVulkan(ax::rhi::GraphicsContext& context,
                      ax::rhi::RenderTarget* target,
                      const falkana::gd22081::GraphicsCommand& command) override;

private:
    static bool decodeBufferType(std::uint32_t target, ax::rhi::BufferType& out);
    static bool decodeBufferUsage(std::uint64_t usage, ax::rhi::BufferUsage& out);
    bool rebuildFramebuffer(std::uint32_t name);

    Gd22081VulkanResourceStore& store_;
    falkana::gd22081::Gd22081GlesShaderProgramState& programs_;
    std::shared_ptr<ax::ProgramState> activeProgramState_;
    std::uint32_t activeProgramId_{0};
    std::uint32_t boundArrayBuffer_{0};
    std::uint32_t boundElementBuffer_{0};
    ax::rhi::DepthStencilDesc depthStencilDesc_{};
    ax::rhi::BlendDesc blendDesc_{};
    std::unordered_map<std::uint32_t, std::shared_ptr<ax::VertexLayout>> vertexLayoutCache_;
    std::unordered_map<std::uint32_t, std::unordered_map<std::int32_t, std::uint32_t>> samplerUnitsByProgram_;
    std::unordered_map<std::string, std::shared_ptr<ax::rhi::Buffer>> convertedIndexBuffers_;
    std::unordered_map<std::string, std::shared_ptr<ax::rhi::Buffer>> packedVertexBuffers_;
    struct FramebufferState { ax::rhi::Texture* color{}; ax::rhi::Texture* depthStencil{}; ax::rhi::RenderTarget* target{}; };
    std::unordered_map<std::uint32_t, FramebufferState> framebuffers_;
    std::vector<ax::rhi::RenderTarget*> retiredRenderTargets_;
    std::unordered_map<std::uint32_t, ax::rhi::Texture*> renderbuffers_;
    std::uint32_t boundFramebuffer_{0};
};

} // namespace falkana::engine
