#pragma once

#include "axmol/base/EventListener.h"
#include "axmol/renderer/RenderTexture.h"
#include "axmol/renderer/RenderTexturePass.h"

namespace falkana::engine {

// GPU-resident temporal outputs:
// motion RGBA8 = signed 16-bit NDC delta X (R,G), signed 16-bit NDC delta Y (B,A)
// depth RGBA8 = normalized linear view depth 24-bit (R,G,B), validity (A).
// The depth color target records the visible sprite surface in Axmol painter
// order. This is appropriate for Geometry Dash's 2D layer compositing, but it
// is not a hardware Z-buffer and must not be interpreted as 3D nearest-depth
// when a renderer uses depth testing or non-painter-ordered geometry.
class TemporalAuxiliaryTarget {
public:
    TemporalAuxiliaryTarget() = default;
    ~TemporalAuxiliaryTarget();

    TemporalAuxiliaryTarget(const TemporalAuxiliaryTarget&) = delete;
    TemporalAuxiliaryTarget& operator=(const TemporalAuxiliaryTarget&) = delete;

    bool initialize(int width, int height);
    void beginMotionPass(const ax::Camera* camera = nullptr);
    void endMotionPass();
    void beginDepthPass(const ax::Camera* camera = nullptr);
    void endDepthPass();

    ax::Texture2D* motionTexture() const noexcept { return _motionTarget; }
    ax::Texture2D* depthTexture() const noexcept { return _depthTarget; }
    bool ready() const noexcept;
    bool active() const noexcept { return _activePass != ActivePass::None; }

private:
    enum class ActivePass : unsigned char { None, Motion, Depth };

    ax::RenderTexture* _motionTarget{nullptr};
    ax::RenderTexture* _depthTarget{nullptr};
    ax::RenderTexturePass* _motionPass{nullptr};
    ax::RenderTexturePass* _depthPass{nullptr};
    ActivePass _activePass{ActivePass::None};
};

} // namespace falkana::engine
