#pragma once

#include "CoreWorkDistributor.h"
#include "GdRenderBatchPlanner.h"
#include "ObjectCollision.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace falkana::gameplay {

struct GdRenderCullInput {
    Rect worldBounds{};
    std::uint64_t materialKey{0};
    bool layerVisible{true};
};

// Parallel broad-phase visibility evaluation followed by a stable, sequential
// adjacent-run planner. No sorting occurs, so transparent/Z submission order
// is preserved exactly.
class GdParallelRenderCull final {
public:
    static bool buildBatchPlan(std::span<const GdRenderCullInput> input,
                               const Rect& viewport,
                               std::size_t maxInstances,
                               std::vector<GdRenderBatchRun>& output) {
        output.clear();
        if (!viewport.valid() || maxInstances == 0)
            return false;

        std::vector<GdRenderBatchCandidate> candidates(input.size());
        core::CoreWorkDistributor::parallelFor(
            input.size(), [&](std::size_t i) {
                const auto& item = input[i];
                const bool intersects =
                    item.worldBounds.valid() &&
                    item.worldBounds.x < viewport.x + viewport.width &&
                    item.worldBounds.x + item.worldBounds.width > viewport.x &&
                    item.worldBounds.y < viewport.y + viewport.height &&
                    item.worldBounds.y + item.worldBounds.height > viewport.y;
                candidates[i] = {item.materialKey,
                                 item.layerVisible && intersects};
            });
        return GdRenderBatchPlanner::build(candidates, maxInstances, output);
    }
};

} // namespace falkana::gameplay
