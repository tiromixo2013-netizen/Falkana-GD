#include "GdRenderBatchPlanner.h"

#include <array>
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    const std::array<GdRenderBatchCandidate, 10> input{{
        {1, true}, {1, true}, {2, true}, {2, true}, {0, false},
        {1, true}, {1, true}, {1, true}, {1, true}, {3, true}
    }};

    std::vector<GdRenderBatchRun> runs;
    assert(GdRenderBatchPlanner::build(input, 3, runs));
    assert(runs.size() == 5);

    const std::array<GdRenderBatchRun, 5> expected{{
        {0, 2, 1}, {2, 2, 2}, {5, 3, 1}, {8, 1, 1}, {9, 1, 3}
    }};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        assert(runs[i].first == expected[i].first);
        assert(runs[i].count == expected[i].count);
        assert(runs[i].materialKey == expected[i].materialKey);
    }

    const std::array<GdRenderBatchCandidate, 4> separated{{
        {7, true}, {0, false}, {7, true}, {7, true}
    }};
    assert(GdRenderBatchPlanner::build(separated, 16, runs));
    assert(runs.size() == 2);
    assert(runs[0].first == 0 && runs[0].count == 1);
    assert(runs[1].first == 2 && runs[1].count == 2);

    assert(!GdRenderBatchPlanner::build(input, 0, runs));
    assert(runs.empty());

    const std::array<GdRenderBatchCandidate, 0> empty{};
    assert(GdRenderBatchPlanner::build(empty, 16, runs));
    assert(runs.empty());
    return 0;
}
