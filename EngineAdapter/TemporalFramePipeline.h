#pragma once

#include <cstdint>
#include <functional>
#include <utility>

#include "TemporalAuxiliaryCapture.h"
#include "TemporalAuxiliaryShader.h"
#include "TemporalHistoryBuffer.h"
#include "TemporalObjectHistory.h"

namespace falkana::engine {

// Stable hand-off contract for temporal upscalers / frame interpolation.
// Textures stay GPU-resident; consumers should sample them directly and must
// honor the validity flags (first frame has no previous color/motion history).
struct TemporalFrameInputs {
    ax::Texture2D* currentColor{nullptr};
    ax::Texture2D* previousColor{nullptr};
    ax::Texture2D* motionVectors{nullptr};
    ax::Texture2D* linearDepth{nullptr};
    std::uint64_t frameId{0};
    int width{0};
    int height{0};
    // Motion RGBA8 packs two UNORM16 values in RG and BA. Decoded vector is
    // current NDC minus previous NDC, clamped to +/- motionMaxAbsNdc.
    float motionMaxAbsNdc{2.0f};
    // Linear depth is normalized to [depthNearPlane, depthFarPlane] and
    // packed as 24-bit big-endian RGB; alpha zero marks an invalid pixel.
    float depthNearPlane{0.1f};
    float depthFarPlane{1000.0f};
    bool previousColorValid{false};
    bool motionVectorsValid{false};
    bool linearDepthValid{false};
};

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

    // The previous texture is the preceding frame, not the latest frame.
    ax::Texture2D* previousColorTexture() const noexcept {
        return _colorHistory.previousCompletedTexture();
    }
    ax::Texture2D* currentColorWriteTexture() const noexcept {
        return _colorHistory.currentWriteTexture();
    }
    ax::Texture2D* latestColorTexture() const noexcept {
        return _colorHistory.lastCompletedTexture();
    }
    ax::Texture2D* motionTexture() const noexcept;
    ax::Texture2D* linearDepthTexture() const noexcept;
    TemporalFrameInputs frameInputs() const noexcept;

    // Register the temporal upscaler / frame-generation hand-off. Invoked only
    // after color, motion and depth captures all completed successfully.
    using TemporalInputConsumer = std::function<void(const TemporalFrameInputs&)>;
    void setTemporalInputConsumer(TemporalInputConsumer consumer) {
        _temporalInputConsumer = std::move(consumer);
    }

    TemporalObjectHistory& objectHistory() noexcept { return _objectHistory; }
    const TemporalObjectHistory& objectHistory() const noexcept { return _objectHistory; }

    bool ready() const noexcept { return _ready; }
    bool capturing() const noexcept { return _capturing; }
    bool historyValid() const noexcept {
        return _colorHistory.previousFrameValid() && _objectHistory.historyValid();
    }
    int width() const noexcept { return _colorHistory.width(); }
    int height() const noexcept { return _colorHistory.height(); }

private:
    TemporalAuxiliaryTarget& _auxiliaryTarget;
    TemporalHistoryBuffer _colorHistory;
    TemporalObjectHistory _objectHistory;
    TemporalAuxiliaryCapture _auxiliaryCapture;
    TemporalAuxiliaryShader* _activeAuxiliaryShader{nullptr};
    TemporalInputConsumer _temporalInputConsumer;
    std::uint64_t _lastCompletedFrameId{0};
    bool _hasCompletedFrame{false};
    bool _auxiliaryValid{false};
    bool _ready{false};
    bool _capturing{false};
};

} // namespace falkana::engine
