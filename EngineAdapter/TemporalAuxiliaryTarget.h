#pragma once

#include "axmol/renderer/RenderTexture.h"
#include "axmol/renderer/RenderTexturePass.h"

namespace falkana::engine {

// Backend-neutral GPU storage for one packed temporal auxiliary buffer.
// RGBA32F channels are reserved for motion.x, motion.y, positive linear depth,
// and validity (1 = valid, 0 = reject). Axmol maps the render target to the
// selected GLES/Vulkan backend.
class TemporalAuxiliaryTarget {
public:
    TemporalAuxiliaryTarget() = default;
    ~TemporalAuxiliaryTarget();

    TemporalAuxiliaryTarget(const TemporalAuxiliaryTarget&) = delete;
    TemporalAuxiliaryTarget& operator=(const TemporalAuxiliaryTarget&) = delete;

    bool initialize(int width, int height);
    void begin(const ax::Camera* camera = nullptr);
    void end();

    ax::Texture2D* texture() const noexcept { return _target; }
    bool ready() const noexcept { return _target != nullptr && _pass != nullptr; }
    bool active() const noexcept { return _active; }

private:
    ax::RenderTexture* _target{nullptr};
    ax::RenderTexturePass* _pass{nullptr};
    bool _active{false};
};

} // namespace falkana::engine
