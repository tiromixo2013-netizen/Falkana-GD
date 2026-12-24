#include "TemporalFramePipeline.h"

namespace falkana::engine {

bool TemporalFramePipeline::initialize(int width, int height) {
    if (_capturing || width <= 0 || height <= 0)
        return false;

    if (!_colorHistory.initialize(width, height) ||
        !_auxiliaryTarget.initialize(width, height))
        return false;
    _ready = true;
    invalidate();
    return true;
}

bool TemporalFramePipeline::captureFrame(
    std::uint64_t frameId,
    const ax::Camera* camera,
    const std::function<void()>& drawColorScene,
    const std::function<bool(bool depthPass)>& prepareAuxiliaryMaterials,
    const std::function<void()>& drawAuxiliaryScene,
    const std::function<void()>& restoreOriginalMaterials) {

    if (!_ready || _capturing || !drawColorScene ||
        !prepareAuxiliaryMaterials || !drawAuxiliaryScene || !restoreOriginalMaterials)
        return false;

    _capturing = true;
    _auxiliaryValid = false;

    if (!_objectHistory.beginFrame(frameId)) {
        _capturing = false;
        return false;
    }

    if (!_colorHistory.beginWrite(frameId, camera)) {
        _objectHistory.invalidate();
        _capturing = false;
        return false;
    }

    // The supplied scene traversal is queued inside the color RenderTexturePass.
    drawColorScene();

    if (!_colorHistory.endWrite()) {
        _objectHistory.invalidate();
        _colorHistory.invalidate();
        _capturing = false;
        return false;
    }

    // Render motion and linear-depth auxiliary targets using the same scene
    // traversal and the per-object matrices exposed by objectHistory().
    _activeAuxiliaryShader = nullptr;
    const auto restoreAuxiliaryMaterials = [&]() {
        restoreOriginalMaterials();
        if (_activeAuxiliaryShader)
            _activeAuxiliaryShader->restoreBlendFuncs();
    };
    const bool auxiliaryOk = _auxiliaryCapture.capture(
        camera, prepareAuxiliaryMaterials, drawAuxiliaryScene, restoreAuxiliaryMaterials);
    if (_activeAuxiliaryShader)
        _activeAuxiliaryShader->restoreBlendFuncs();
    _activeAuxiliaryShader = nullptr;

    if (!auxiliaryOk || !_objectHistory.endFrame()) {
        _objectHistory.invalidate();
        _colorHistory.invalidate();
        _capturing = false;
        return false;
    }

    _lastCompletedFrameId = frameId;
    _hasCompletedFrame = true;
    _auxiliaryValid = true;
    _capturing = false;

    // Deliver GPU-resident inputs only after all passes and history commits
    // succeeded. Consumers can enqueue their own Vulkan reconstruction pass.
    if (_temporalInputConsumer) {
        const auto inputs = frameInputs();
        if (inputs.currentColor && inputs.linearDepthValid)
            _temporalInputConsumer(inputs);
    }
    return true;
}

bool TemporalFramePipeline::applySpriteAuxiliary(
    TemporalAuxiliaryShader& shader,
    ax::Sprite* sprite,
    std::uint64_t stableObjectId,
    const ax::Mat4& currentMvp,
    const ax::Mat4& modelView,
    bool depthOutput,
    float maxAbsNdc,
    float nearPlane,
    float farPlane,
    float alphaThreshold) {
    if (!_capturing || !_objectHistory.frameActive() || !sprite || stableObjectId == 0)
        return false;

    if (_activeAuxiliaryShader && _activeAuxiliaryShader != &shader)
        _activeAuxiliaryShader->restoreBlendFuncs();
    _activeAuxiliaryShader = &shader;

    const auto previous = _objectHistory.previousMvp(stableObjectId, currentMvp);
    if (!shader.apply(sprite, stableObjectId, currentMvp, previous.mvp, modelView,
                      previous.valid, depthOutput, maxAbsNdc, nearPlane, farPlane,
                      alphaThreshold))
        return false;

    return _objectHistory.recordCurrent(stableObjectId, currentMvp);
}

void TemporalFramePipeline::invalidate() noexcept {
    if (_activeAuxiliaryShader)
        _activeAuxiliaryShader->restoreBlendFuncs();
    _activeAuxiliaryShader = nullptr;
    _colorHistory.invalidate();
    _objectHistory.invalidate();
    _lastCompletedFrameId = 0;
    _hasCompletedFrame = false;
    _auxiliaryValid = false;
}

ax::Texture2D* TemporalFramePipeline::motionTexture() const noexcept {
    return _auxiliaryTarget.motionTexture();
}

ax::Texture2D* TemporalFramePipeline::linearDepthTexture() const noexcept {
    return _auxiliaryTarget.depthTexture();
}

TemporalFrameInputs TemporalFramePipeline::frameInputs() const noexcept {
    TemporalFrameInputs inputs{};
    if (!_hasCompletedFrame || _capturing)
        return inputs;

    inputs.currentColor = _colorHistory.lastCompletedTexture();
    inputs.previousColor = _colorHistory.previousCompletedTexture();
    inputs.motionVectors = _auxiliaryValid ? _auxiliaryTarget.motionTexture() : nullptr;
    inputs.linearDepth = _auxiliaryValid ? _auxiliaryTarget.depthTexture() : nullptr;
    inputs.frameId = _lastCompletedFrameId;
    inputs.width = _colorHistory.width();
    inputs.height = _colorHistory.height();
    inputs.previousColorValid = inputs.previousColor != nullptr;
    // Motion is meaningful only when both the image and per-object histories
    // span consecutive completed frames. First-frame pixels are explicitly invalid.
    inputs.motionVectorsValid = _auxiliaryValid &&
        _colorHistory.previousFrameValid() && _objectHistory.historyValid();
    inputs.linearDepthValid = _auxiliaryValid && inputs.linearDepth != nullptr;
    return inputs;
}

} // namespace falkana::engine
