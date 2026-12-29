#pragma once

#include "falkana/runtime/worker_pool.hpp"

#include <cstddef>
#include <vector>

namespace falkana::gameplay {

// Immutable values returned by GameObject's position-limit virtual getter
// (vtable slot +0x540). The caller resolves objects and captures these values
// on the simulation thread before dispatching this arithmetic batch.
struct PositionLimitSample {
    float x{};
    float y{};
    float lowerX{};
    float lowerY{};
    float upperX{};
    float upperY{};
    bool hasLowerX{};
    bool hasLowerY{};
    bool hasUpperX{};
    bool hasUpperY{};
};

struct PositionLimitResult {
    float x{};
    float y{};
};

// Mirrors Global::applyPositionLimits (Android64 VA 0x0095c2d0):
// lower X, lower Y, upper X, upper Y, in that exact order.
// No virtual calls, GameObject access, or shared writes occur here.
inline std::vector<PositionLimitResult> applyPositionLimitsSnapshotBatch(
    const std::vector<PositionLimitSample>& samples,
    runtime::WorkerPool* workers = nullptr,
    std::size_t minimumParallelCount = 128U) {
    std::vector<PositionLimitResult> output(samples.size());
    const auto evaluateRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i) {
            const auto& sample = samples[i];
            float x = sample.x;
            float y = sample.y;
            if (sample.hasLowerX && x < sample.lowerX) x = sample.lowerX;
            if (sample.hasLowerY && y < sample.lowerY) y = sample.lowerY;
            if (sample.hasUpperX && sample.upperX < x) x = sample.upperX;
            if (sample.hasUpperY && sample.upperY < y) y = sample.upperY;
            output[i] = {x, y};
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
