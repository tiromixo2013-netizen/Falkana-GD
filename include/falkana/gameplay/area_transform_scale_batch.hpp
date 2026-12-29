#pragma once

#include "falkana/runtime/worker_pool.hpp"

#include <cstddef>
#include <vector>

namespace falkana::gameplay {

// Value-only inputs captured after the original area/radius/easing decisions.
// This kernel intentionally performs only the independent scale interpolation
// and offset-delta arithmetic found in processAreaTransformGroupAction
// (Android64 VA 0x00973818). It does not read or mutate GameObjects.
struct AreaTransformScaleSample {
    float easedProgress{};
    float targetScaleX{1.0F};
    float targetScaleY{1.0F};
    float objectScaleOffsetX{};
    float objectScaleOffsetY{};
};

struct AreaTransformScaleDelta {
    float x{};
    float y{};
};

inline std::vector<AreaTransformScaleDelta> evaluateAreaTransformScaleBatch(
    const std::vector<AreaTransformScaleSample>& samples,
    runtime::WorkerPool* workers = nullptr,
    std::size_t minimumParallelCount = 128U) {
    std::vector<AreaTransformScaleDelta> output(samples.size());
    const auto evaluateRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i) {
            const auto& sample = samples[i];
            // Preserve the recovered operation order:
            // scale = (1 - eased) * (target - 1) + 1
            // delta = objectScaleOffset * (scale - 1)
            const float inverseProgress = 1.0F - sample.easedProgress;
            const float scaleX =
                inverseProgress * (sample.targetScaleX - 1.0F) + 1.0F;
            const float scaleY =
                inverseProgress * (sample.targetScaleY - 1.0F) + 1.0F;
            output[i].x = sample.objectScaleOffsetX * (scaleX - 1.0F);
            output[i].y = sample.objectScaleOffsetY * (scaleY - 1.0F);
        }
    };

    if (workers != nullptr && samples.size() >= minimumParallelCount) {
        workers->parallelFor(samples.size(), 32U, evaluateRange);
    } else {
        evaluateRange(0U, samples.size());
    }
    return output;
}

} // namespace falkana::gameplay
