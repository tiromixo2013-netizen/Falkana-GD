#include "TemporalFramePipeline.h"

namespace falkana::engine {

bool TemporalFramePipeline::initialize(int width, int height, std::size_t maxGpuBytes) {
    if (_capturing || width <= 0 || height <= 0 ||
        maxGpuBytes < kNominalBytesPerPixel)
        return false;

    _ready = false;
    invalidate();

    // The pipeline owns exactly four RGBA8 images: two color-history slots,
    // one motion target and one linear-depth target. Bound their nominal
    // aggregate size before asking the Vulkan allocator for any image.
    const std::uint64_t maxPixels =
        static_cast<std::uint64_t>(maxGpuBytes / kNominalBytesPerPixel);
    const std::uint64_t requestedPixels =
        static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
    if (maxPixels == 0 || requestedPixels == 0)
        return false;

    int allocationWidth = width;
    int allocationHeight = height;
    if (requestedPixels > maxPixels) {
        const double scale = std::sqrt(
            static_cast<double>(maxPixels) / static_cast<double>(requestedPixels));
        allocationWidth = std::max(1, static_cast<int>(
            std::floor(static_cast<double>(width) * scale)));
        allocationHeight = std::max(1, static_cast<int>(
            std::floor(static_cast<double>(height) * scale)));

        while (static_cast<std::uint64_t>(allocationWidth) *
                   static_cast<std::uint64_t>(allocationHeight) > maxPixels) {
            if (allocationWidth >= allocationHeight && allocationWidth > 1)
                --allocationWidth;
            else if (allocationHeight > 1)
                --allocationHeight;
            else
                return false;
        }
    }

    if (!_colorHistory.initialize(allocationWidth, allocationHeight))
        return false;
    if (!_auxiliaryTarget.initialize(allocationWidth, allocationHeight)) {
        _colorHistory.invalidate();
        return false;
    }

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

    _capturing = false;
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
}

ax::Texture2D* TemporalFramePipeline::motionTexture() const noexcept {
    return _auxiliaryTarget.motionTexture();
}

ax::Texture2D* TemporalFramePipeline::linearDepthTexture() const noexcept {
    return _auxiliaryTarget.depthTexture();
}

} // namespace falkana::engine
