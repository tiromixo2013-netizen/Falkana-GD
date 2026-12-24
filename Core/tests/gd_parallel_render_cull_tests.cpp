#include "GdParallelRenderCull.h"

#include <array>
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    const Rect viewport{0, 0, 100, 100};
    const std::array<GdRenderCullInput, 8> input{{
        {{0, 0, 10, 10}, 1, true},
        {{10, 10, 10, 10}, 1, true},
        {{120, 10, 10, 10}, 1, true},
        {{20, 20, 10, 10}, 2, true},
        {{30, 30, 10, 10}, 2, false},
        {{40, 40, 10, 10}, 2, true},
        {{-20, 0, 10, 10}, 3, true},
        {{90, 90, 20, 20}, 3, true}
    }};
    std::vector<GdRenderBatchRun> runs;
    const bool initialPlanBuilt = GdParallelRenderCull::buildBatchPlan(input, viewport, 8, runs);
    assert(initialPlanBuilt);
    assert(runs.size() == 4);
    assert(runs[0].first == 0 && runs[0].count == 2 && runs[0].materialKey == 1);
    assert(runs[1].first == 3 && runs[1].count == 1 && runs[1].materialKey == 2);
    assert(runs[2].first == 5 && runs[2].count == 1 && runs[2].materialKey == 2);
    assert(runs[3].first == 7 && runs[3].count == 1 && runs[3].materialKey == 3);

    const bool invalidPlanBuilt = GdParallelRenderCull::buildBatchPlan(
        input, Rect{0, 0, 0, 0}, 8, runs);
    assert(!invalidPlanBuilt);
    assert(runs.empty());

    // Force the worker-pool path and ensure parallel visibility evaluation
    // still produces one stable contiguous batch without dropping entries.
    std::vector<GdRenderCullInput> large(4096);
    for (auto& item : large)
        item = {{1, 1, 2, 2}, 77, true};
    const bool largePlanBuilt = GdParallelRenderCull::buildBatchPlan(
        large, viewport, 5000, runs);
    assert(largePlanBuilt);
    assert(runs.size() == 1);
    assert(runs[0].first == 0 && runs[0].count == large.size());
    assert(runs[0].materialKey == 77);
    return 0;
}
