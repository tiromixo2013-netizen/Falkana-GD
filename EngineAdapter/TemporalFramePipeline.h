#pragma once

#include <cstdint>
#include <functional>

#include "TemporalAuxiliaryCapture.h"
#include "TemporalAuxiliaryShader.h"
#include "TemporalHistoryBuffer.h"
#include "TemporalObjectHistory.h"

namespace falkana::engine {

// Coordinates the color-frame history and auxiliary motion/depth passes.
// The caller supplies the actual Axmol scene traversal/material preparation;
// this class does not pretend to own or replace the game's renderer.
class TemporalFramePipeline {
public:
    explicit TemporalFramePipeline(TemporalAuxiliaryTarget& auxiliaryTarget)
        : _auxiliaryTarget(auxiliaryTarget), _auxiliaryCapture(auxiliaryTarget) {}

    TemporalFramePipeline(const TemporalFramePipeline&) = delete;
    TemporalFramePipeline& operator=(const TemporalFramePipeline&) = delete;

    bool initialize(int width, int height);

    bool captureFrame(
        std::uint64_t frameId,
        const ax::Camera* camera,
        const std::function<void()>& drawColorScene,
        const std::function<bool(bool depthPass)>& prepareAuxiliaryMaterials,
        const std::function<void()>& drawAuxiliaryScene,
        const std::function<void()>& restoreOriginalMaterials);

    // Call from prepareAuxiliaryMaterials for each visible Sprite in both
    // auxiliary passes. The committed previous transform remains unchanged
    // until endFrame, while the current transform is staged transactionally.
    bool applySpriteAuxiliary(TemporalAuxiliaryShader& shader,
                              ax::Sprite* sprite,
                              std::uint64_t stableObjectId,
                              const ax::Mat4& currentMvp,
                              const ax::Mat4& modelView,
                              bool depthOutput,
                              float maxAbsNdc = 2.0f,
                              float nearPlane = 0.1f,
                              float farPlane = 1000.0f,
                              float alphaThreshold = 0.01f);

    void invalidate() noexcept;

    ax::Texture2D* previousColorTexture() const noexcept {
        return _colorHistory.lastCompletedTexture();
    }
    ax::Texture2D* currentColorWriteTexture() const noexcept {
        return _colorHistory.currentWriteTexture();
    }
    ax::Texture2D* latestColorTexture() const noexcept {
        return _colorHistory.lastCompletedTexture();
    }
    ax::Texture2D* motionTexture() const noexcept;
    ax::Texture2D* linearDepthTexture() const noexcept;

    TemporalObjectHistory& objectHistory() noexcept { return _objectHistory; }
    const TemporalObjectHistory& objectHistory() const noexcept { return _objectHistory; }

    bool ready() const noexcept { return _ready; }
    bool capturing() const noexcept { return _capturing; }
    bool historyValid() const noexcept { return _colorHistory.historyValid() && _objectHistory.historyValid(); }
    int width() const noexcept { return _colorHistory.width(); }
    int height() const noexcept { return _colorHistory.height(); }

private:
    TemporalAuxiliaryTarget& _auxiliaryTarget;
    TemporalHistoryBuffer _colorHistory;
    TemporalObjectHistory _objectHistory;
    TemporalAuxiliaryCapture _auxiliaryCapture;
    TemporalAuxiliaryShader* _activeAuxiliaryShader{nullptr};
    bool _ready{false};
    bool _capturing{false};
};

} // namespace falkana::engine
