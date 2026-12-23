#include "GdLevelSpatialIndex.h"
#include <array>
#include <cassert>
#include <limits>
#include <string>
#include <vector>
using namespace falkana::gameplay;

namespace {
GdLevelObject objectAt(double x) {
    GdLevelObject object;
    object.properties.emplace(2, std::to_string(x));
    object.properties.emplace(3, "0");
    return object;
}
}
int main() {
    std::array<GdLevelObject, 7> objects{
        objectAt(50), objectAt(260), objectAt(120), objectAt(680),
        objectAt(400), objectAt(610), objectAt(310)
    };
    GdLevelSpatialIndex index(100.0);
    assert(index.build(objects));
    assert(index.valid());
    assert(index.objectCount() == objects.size());
    assert(index.sectionCount() == 7);

    // The engine's parallel preprocessing path supplies this same immutable
    // coordinate buffer to both gameplay and render indexes.
    const std::array<double, 7> preExtracted{50, 260, 120, 680, 400, 610, 310};
    GdLevelSpatialIndex sharedCoordinates(100.0);
    assert(sharedCoordinates.buildFromXPositions(preExtracted));
    assert(sharedCoordinates.valid());
    assert(sharedCoordinates.objectCount() == objects.size());
    std::vector<std::size_t> sharedCandidates;
    assert(sharedCoordinates.queryCollisionCandidates(410, 180, 220, sharedCandidates));
    assert(sharedCandidates.size() == 5);
    const std::array<std::size_t, 5> sharedExpected{1, 3, 4, 5, 6};
    for (std::size_t i = 0; i < sharedCandidates.size(); ++i)
        assert(sharedCandidates[i] == sharedExpected[i]);

    std::vector<std::size_t> candidates;
    assert(index.queryCollisionCandidates(410, 180, 220, candidates));
    const std::array<std::size_t, 5> expected{1, 3, 4, 5, 6};
    assert(candidates.size() == expected.size());
    for (std::size_t i=0; i<expected.size(); ++i) assert(candidates[i] == expected[i]);

    candidates.clear();
    assert(index.queryCollisionCandidates(120, 100, 200, candidates));
    const std::array<std::size_t, 4> movedExpected{0, 1, 2, 6};
    assert(candidates.size() == movedExpected.size());
    for (std::size_t i=0; i<movedExpected.size(); ++i) assert(candidates[i] == movedExpected[i]);

    // A swept player window selects only nearby chunks, including object reach.
    candidates.clear();
    assert(index.queryCollisionCandidates(Rect{390, -10, 20, 20}, 35.0,
                                           15.0, 40.0, candidates));
    const std::array<std::size_t, 4> sweptExpected{1, 3, 4, 6};
    assert(candidates.size() == sweptExpected.size());
    for (std::size_t i = 0; i < sweptExpected.size(); ++i)
        assert(candidates[i] == sweptExpected[i]);

    candidates = {999};
    assert(!index.queryCollisionCandidates(std::numeric_limits<double>::quiet_NaN(),100,100,candidates));
    assert(candidates.size()==1 && candidates.front()==999);

    candidates = {999};
    assert(!index.queryCollisionCandidates(Rect{0, 0, 0, 10}, 0, 0, 0, candidates));
    assert(candidates.size() == 1 && candidates.front() == 999);
    assert(!index.queryCollisionCandidates(Rect{0, 0, 10, 10},
                                           std::numeric_limits<double>::infinity(),
                                           0, 0, candidates));
    assert(candidates.size() == 1 && candidates.front() == 999);

    GdLevelSpatialIndex invalid(0.0);
    assert(!invalid.build(objects));
    assert(!invalid.valid());
    return 0;
}
