#include "ObjectSectionIndex.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <vector>

using falkana::gameplay::ObjectSectionIndex;

int main() {
    constexpr std::array<double, 8> x{0.0, 99.9, 100.0, 199.0, 200.0, -5.0, 301.0, 100.0};
    ObjectSectionIndex index(100.0);
    index.build(x);

    if (!index.valid() || index.objectCount() != x.size()) return 1;
    if (index.sectionForX(-5.0) != 0 || index.sectionForX(99.9) != 0) return 2;
    if (index.sectionForX(100.0) != 1 || index.sectionForX(200.0) != 2) return 3;

    const auto s0 = index.objectsInSection(0);
    if (s0.size() != 3 || s0[0] != 0 || s0[1] != 1 || s0[2] != 5) return 4;
    const auto s1 = index.objectsInSection(1);
    if (s1.size() != 3 || s1[0] != 2 || s1[1] != 3 || s1[2] != 7) return 5;
    const auto s2 = index.objectsInSection(2);
    if (s2.size() != 1 || s2[0] != 4) return 6;
    const auto s3 = index.objectsInSection(3);
    if (s3.size() != 1 || s3[0] != 6) return 7;
    if (!index.objectsInSection(99).empty()) return 8;

    std::array<std::size_t, 1> prefix{99};
    std::vector<std::size_t> candidates(prefix.begin(), prefix.end());
    index.appendObjectsInSections(1, 3, candidates);
    constexpr std::array<std::size_t, 5> expectedCandidates{99, 2, 3, 4, 7};
    if (!std::equal(candidates.begin(), candidates.end(), expectedCandidates.begin(), expectedCandidates.end())) return 11;
    index.appendObjectsInSections(3, 999, candidates);
    if (candidates.size() != 6 || candidates.back() != 6) return 12;

    // Reports the retained capacity of the two compact CSR arrays.
    if (index.estimatedStorageBytes() <
        (index.sectionCount() + 1 + x.size()) * sizeof(std::size_t)) return 13;

    ObjectSectionIndex invalid(0.0);
    invalid.build(x);
    if (invalid.valid() || invalid.sectionCount() != 0) return 9;

    constexpr std::array<double, 3> invalidPositions{
        0.0, std::numeric_limits<double>::infinity(), 10.0
    };
    ObjectSectionIndex finiteOnly;
    finiteOnly.build(invalidPositions);
    if (finiteOnly.objectsInSection(0).size() != 2 ||
        finiteOnly.objectsInSection(0)[0] != 0 ||
        finiteOnly.objectsInSection(0)[1] != 2) return 10;

    ObjectSectionIndex empty;
    empty.build({});
    if (empty.sectionCount() != 0 || empty.objectCount() != 0 ||
        empty.estimatedStorageBytes() != 0) return 14;

    return 0;
}
