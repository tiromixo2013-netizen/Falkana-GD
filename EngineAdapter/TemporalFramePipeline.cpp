#include "TemporalFramePipeline.h"

namespace falkana::engine {

bool TemporalFramePipeline::initialize(int width, int height) {
    if (_capturing || width <= 0 || height <= 0)
        return false;

    if (!_colorHistory.initialize(width, height))
        return false;

    // The auxiliary target is initialized by its owner before construction.
    // The capture wrapper validates readiness at frame time.
    _ready = true;
    invalidate();
    return true;
}

bool TemporalFramePipeline::captureFrame(
    std::uint64_t frameId,
    const ax::Camera* camera,
    const std::function<void()>& drawColorScene,
    const std::function<bool(bool depthPass)>& prepareAuxiliaryMaterials,
    const std::function<void()>& drawAuxiliaryScene) {

    if (!_ready || _capturing || !drawColorScene ||
        !prepareAuxiliaryMaterials || !drawAuxiliaryScene)
        return false;

    _capturing = true;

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
    const bool auxiliaryOk = _auxiliaryCapture.capture(
        camera, prepareAuxiliaryMaterials, drawAuxiliaryScene);

    if (!auxiliaryOk || !_objectHistory.endFrame()) {
        _objectHistory.invalidate();
        _colorHistory.invalidate();
        _capturing = false;
        return false;
    }

    _capturing = false;
    return true;
}

void TemporalFramePipeline::invalidate() noexcept {
    _colorHistory.invalidate();
    _objectHistory.invalidate();
}

ax::Texture2D* TemporalFramePipeline::motionTexture() const noexcept {
    return nullptr;
}

ax::Texture2D* TemporalFramePipeline::linearDepthTexture() const noexcept {
    return nullptr;
}

} // namespace falkana::engine
