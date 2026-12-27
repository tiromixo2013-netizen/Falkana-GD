#include "falkana/gameplay/motion_depth_pipeline.hpp"

#include <cmath>
#include <limits>

namespace falkana::gameplay {
namespace {

bool projectUv(const ClipPosition& clip, float& u, float& v) noexcept {
    if (!std::isfinite(clip.x) || !std::isfinite(clip.y) ||
        !std::isfinite(clip.w) || std::fabs(clip.w) <=
            std::numeric_limits<float>::epsilon()) {
        return false;
    }
    const float inverseW = 1.0f / clip.w;
    const float ndcX = clip.x * inverseW;
    const float ndcY = clip.y * inverseW;
    if (!std::isfinite(ndcX) || !std::isfinite(ndcY)) return false;
    u = ndcX * 0.5f + 0.5f;
    v = ndcY * 0.5f + 0.5f;
    return std::isfinite(u) && std::isfinite(v);
}

MotionDepthOutput calculate(const MotionDepthInput& input,
                            std::uint32_t width,
                            std::uint32_t height) noexcept {
    MotionDepthOutput output{};
    output.objectId = input.objectId;

    float previousU = 0.0f, previousV = 0.0f;
    float currentU = 0.0f, currentV = 0.0f;
    if (width != 0U && height != 0U &&
        projectUv(input.previousClip, previousU, previousV) &&
        projectUv(input.currentClip, currentU, currentV)) {
        output.motionUvX = previousU - currentU;
        output.motionUvY = previousV - currentV;
        output.motionPixelsX = output.motionUvX * static_cast<float>(width);
        output.motionPixelsY = output.motionUvY * static_cast<float>(height);
        output.motionValid = std::isfinite(output.motionPixelsX) &&
                             std::isfinite(output.motionPixelsY);
    }

    if (input.depthValid && std::isfinite(input.linearDepth) &&
        input.linearDepth >= 0.0f && input.linearDepth <= 1.0f) {
        output.linearDepth = input.linearDepth;
        output.depthValid = true;
    }
    return output;
}

} // namespace

MotionDepthFrame MotionDepthPipeline::build(
    std::uint32_t frameIndex,
    std::uint32_t viewportWidth,
    std::uint32_t viewportHeight,
    const std::vector<MotionDepthInput>& inputs,
    runtime::WorkerPool* workers,
    std::size_t minimumParallelCount) {
    MotionDepthFrame frame{};
    frame.frameIndex = frameIndex;
    frame.viewportWidth = viewportWidth;
    frame.viewportHeight = viewportHeight;
    frame.objects.resize(inputs.size());

    const auto calculateRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i)
            frame.objects[i] = calculate(inputs[i], viewportWidth, viewportHeight);
    };

    if (workers && inputs.size() >= minimumParallelCount && minimumParallelCount > 0U) {
        workers->parallelFor(inputs.size(), minimumParallelCount, calculateRange);
    } else {
        calculateRange(0U, inputs.size());
    }
    return frame;
}

} // namespace falkana::gameplay
