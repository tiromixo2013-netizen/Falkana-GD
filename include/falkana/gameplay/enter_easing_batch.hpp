#pragma once

#include "falkana/runtime/worker_pool.hpp"

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace falkana::gameplay {

// Immutable inputs captured on the simulation thread. easingType -1 is the
// original pass-through branch; -2 delegates to GameToolbox and is deliberately
// rejected here because that routine has not been proven thread-safe.
struct EnterEasingSample {
    float progress{};
    int tableOffset{};
    int easingType{};
};

struct EnterEasingBatchResult {
    std::vector<float> values;
    std::vector<unsigned char> valid;
};

// Computes only the table-backed/pass-through portion of
// GJBaseGameLayer::getEnterEasingValue (Android64 VA 0x0095846c).
// tableScale and inverseScale are explicit because the binary constants still
// need exact extraction. The caller must pass a copied, immutable easing table.
// Invalid indices and GameToolbox (-2) samples are marked invalid, never read OOB.
inline EnterEasingBatchResult evaluateEnterEasingSnapshotBatch(
    const std::vector<EnterEasingSample>& samples,
    const std::vector<float>& immutableTable,
    float tableScale,
    float inverseScale,
    runtime::WorkerPool* workers = nullptr,
    std::size_t minimumParallelCount = 128U) {
    EnterEasingBatchResult result;
    result.values.resize(samples.size());
    result.valid.assign(samples.size(), 0U);

    const auto evaluateRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i) {
            const auto& sample = samples[i];
            if (!std::isfinite(sample.progress)) continue;
            if (sample.easingType == -1) {
                result.values[i] = sample.progress;
                result.valid[i] = 1U;
                continue;
            }
            if (sample.easingType == -2 || !std::isfinite(tableScale) ||
                !std::isfinite(inverseScale) || tableScale == 0.0F) continue;

            const float scaled = sample.progress * tableScale;
            if (!std::isfinite(scaled) ||
                scaled < static_cast<float>(std::numeric_limits<int>::min()) ||
                scaled > static_cast<float>(std::numeric_limits<int>::max())) continue;
            const int step = static_cast<int>(scaled); // truncation matches the recovered cast
            const long long index = static_cast<long long>(sample.tableOffset) + step;
            if (index < 0 || index + 1 >= static_cast<long long>(immutableTable.size())) continue;

            const float lower = immutableTable[static_cast<std::size_t>(index)];
            const float upper = immutableTable[static_cast<std::size_t>(index + 1)];
            const float fraction = sample.progress -
                inverseScale * static_cast<float>(step);
            result.values[i] = lower + tableScale * (upper - lower) * fraction;
            result.valid[i] = 1U;
        }
    };

    if (workers != nullptr && samples.size() >= minimumParallelCount) {
        workers->parallelFor(samples.size(), 32U, evaluateRange);
    } else {
        evaluateRange(0U, samples.size());
    }
    return result;
}

} // namespace falkana::gameplay
