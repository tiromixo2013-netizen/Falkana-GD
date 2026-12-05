#pragma once

#include <cstddef>
#include <span>
#include <utility>

namespace falkana::core {

// Stable, allocation-free compaction for already ordered candidate streams.
// The caller owns ordering and predicate semantics; this helper never sorts,
// deduplicates, parallelizes, or changes collision/update order.
template <class T, class Predicate>
bool gd22StableFilterCandidates(std::span<const T> input,
                                std::span<T> output,
                                Predicate&& keep,
                                std::size_t& written) {
    written = 0;
    // Preflight capacity so failure never leaves a partially written result.
    if (output.size() < input.size())
        return false;

    for (const T& value : input) {
        if (std::forward<Predicate>(keep)(value))
            output[written++] = value;
    }
    return true;
}

} // namespace falkana::core
