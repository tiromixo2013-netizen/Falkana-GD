#pragma once

#include "falkana/runtime/worker_pool.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace falkana::gameplay {

// Camera-projected coordinates supplied by the renderer/adapter. These are
// clip-space values from the previous and current rendered frames; the core
// never invents projection or depth from gameplay zOrder/zLayer.
struct ClipPosition {
    float x{};
    float y{};
    float w{1.0f};
};

struct MotionDepthInput {
    std::uint64_t objectId{};
    ClipPosition previousClip{};
    ClipPosition currentClip{};
    // Renderer-provided normalized linear depth for the current frame [0,1].
    float linearDepth{};
    bool depthValid{};
};

struct MotionDepthOutput {
    std::uint64_t objectId{};
    // Current-to-previous UV displacement, in the same UV orientation as the
    // supplied projection. Suitable for reprojection consumers after adapter
    // convention checks; not a substitute for a hardware depth attachment.
    float motionUvX{};
    float motionUvY{};
    float motionPixelsX{};
    float motionPixelsY{};
    float linearDepth{};
    bool motionValid{};
    bool depthValid{};
};

struct MotionDepthFrame {
    std::uint32_t frameIndex{};
    std::uint32_t viewportWidth{};
    std::uint32_t viewportHeight{};
    std::vector<MotionDepthOutput> objects;
};

class MotionDepthPipeline {
public:
    // Inputs must be immutable snapshots captured at frame boundaries. Each
    // output slot is written by exactly one task; output order matches input.
    // The worker pool only performs pure projection math, never scene access.
    [[nodiscard]] static MotionDepthFrame build(
        std::uint32_t frameIndex,
        std::uint32_t viewportWidth,
        std::uint32_t viewportHeight,
        const std::vector<MotionDepthInput>& inputs,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelCount = 256);
};

} // namespace falkana::gameplay
