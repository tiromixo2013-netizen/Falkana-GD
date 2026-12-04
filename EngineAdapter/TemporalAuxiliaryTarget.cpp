#include "TemporalAuxiliaryTarget.h"

namespace falkana::engine {

TemporalAuxiliaryTarget::~TemporalAuxiliaryTarget() {
    endMotionPass();
    endDepthPass();
    if (_motionPass) _motionPass->release();
    if (_depthPass) _depthPass->release();
    if (_motionTarget) _motionTarget->release();
    if (_depthTarget) _depthTarget->release();
}

bool TemporalAuxiliaryTarget::initialize(int width, int height) {
    if (active() || width <= 0 || height <= 0)
        return false;

    if (_motionPass) { _motionPass->release(); _motionPass = nullptr; }
    if (_depthPass) { _depthPass->release(); _depthPass = nullptr; }
    if (_motionTarget) { _motionTarget->release(); _motionTarget = nullptr; }
    if (_depthTarget) { _depthTarget->release(); _depthTarget = nullptr; }

    // RGBA8 is color-renderable on the GLES 3.x baseline and Vulkan.
    _motionTarget = ax::RenderTexture::create(width, height, ax::rhi::PixelFormat::RGBA8,
                                               ax::rhi::PixelFormat::D24S8);
    if (_motionTarget)
        _motionTarget->retain();
    _depthTarget = ax::RenderTexture::create(width, height, ax::rhi::PixelFormat::RGBA8,
                                              ax::rhi::PixelFormat::D24S8);
    if (_depthTarget)
        _depthTarget->retain();
    if (!_motionTarget || !_depthTarget) {
        if (_motionTarget) { _motionTarget->release(); _motionTarget = nullptr; }
        if (_depthTarget) { _depthTarget->release(); _depthTarget = nullptr; }
        return false;
    }

    _motionPass = ax::RenderTexturePass::obtain(_motionTarget);
    _depthPass = ax::RenderTexturePass::obtain(_depthTarget);
    return ready();
}

bool TemporalAuxiliaryTarget::ready() const noexcept {
    return _motionTarget && _depthTarget && _motionPass && _depthPass;
}

void TemporalAuxiliaryTarget::beginMotionPass(const ax::Camera* camera) {
    if (!ready() || active()) return;
    _motionPass->begin(camera);
    _motionPass->clearAll({.color = ax::Color(0, 0, 0, 0), .depth = 1.0f, .stencil = 0});
    _activePass = ActivePass::Motion;
}

void TemporalAuxiliaryTarget::endMotionPass() {
    if (_activePass != ActivePass::Motion) return;
    _motionPass->end();
    _activePass = ActivePass::None;
}

void TemporalAuxiliaryTarget::beginDepthPass(const ax::Camera* camera) {
    if (!ready() || active()) return;
    _depthPass->begin(camera);
    _depthPass->clear(ax::ClearFlag::COLOR | ax::ClearFlag::DEPTH | ax::ClearFlag::STENCIL,
                      {.color = ax::Color(0, 0, 0, 0), .depth = 1.0f, .stencil = 0});
    _activePass = ActivePass::Depth;
}

void TemporalAuxiliaryTarget::endDepthPass() {
    if (_activePass != ActivePass::Depth) return;
    _depthPass->end();
    _activePass = ActivePass::None;
}

} // namespace falkana::engine
