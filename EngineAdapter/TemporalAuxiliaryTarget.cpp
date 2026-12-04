#include "TemporalAuxiliaryTarget.h"

namespace falkana::engine {

TemporalAuxiliaryTarget::~TemporalAuxiliaryTarget() {
    if (_active)
        end();
    if (_pass) {
        _pass->release();
        _pass = nullptr;
    }
    if (_target) {
        _target->release();
        _target = nullptr;
    }
}

bool TemporalAuxiliaryTarget::initialize(int width, int height) {
    if (_active || width <= 0 || height <= 0)
        return false;

    if (_pass) {
        _pass->release();
        _pass = nullptr;
    }
    if (_target) {
        _target->release();
        _target = nullptr;
    }

    _target = ax::RenderTexture::create(width, height, ax::rhi::PixelFormat::RGBA32F,
                                        ax::rhi::PixelFormat::D24S8);
    if (!_target)
        return false;

    _target->retain();
    _pass = ax::RenderTexturePass::obtain(_target);
    if (!_pass) {
        _target->release();
        _target = nullptr;
        return false;
    }
    return true;
}

void TemporalAuxiliaryTarget::begin(const ax::Camera* camera) {
    if (!ready() || _active)
        return;
    _pass->begin(camera);
    _pass->clear(ax::ClearFlag::COLOR | ax::ClearFlag::DEPTH,
                 {.color = ax::Color(0, 0, 0, 0), .depth = 1.0f});
    _active = true;
}

void TemporalAuxiliaryTarget::end() {
    if (!_active)
        return;
    _pass->end();
    _active = false;
}

} // namespace falkana::engine
