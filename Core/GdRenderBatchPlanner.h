#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace falkana::gameplay {

// A candidate is batchable only when its material key is stable for the draw.
// The key must include every state that cannot vary per instance (texture,
// blend mode, shader/program, sampler and any fixed pipeline state).
struct GdRenderBatchCandidate {
    std::uint64_t materialKey{0};
    bool eligible{false};
};

struct GdRenderBatchRun {
    std::size_t first{0};
    std::size_t count{0};
    std::uint64_t materialKey{0};
};

// Forms only adjacent runs. It deliberately never sorts candidates: transparent
// sprites and equal-Z submission order must remain identical to the source list.
class GdRenderBatchPlanner final {
public:
    static bool build(std::span<const GdRenderBatchCandidate> candidates,
                      std::size_t maxInstances,
                      std::vector<GdRenderBatchRun>& output) {
        if (maxInstances == 0)
            return false;

        output.clear();
        std::size_t runFirst = 0;
        std::size_t runCount = 0;
        std::uint64_t runKey = 0;

        const auto flush = [&]() {
            if (runCount != 0)
                output.push_back({runFirst, runCount, runKey});
            runCount = 0;
        };

        for (std::size_t i = 0; i < candidates.size(); ++i) {
            const auto& candidate = candidates[i];
            if (!candidate.eligible) {
                flush();
                continue;
            }

            if (runCount != 0 &&
                (candidate.materialKey != runKey || runCount >= maxInstances))
                flush();

            if (runCount == 0) {
                runFirst = i;
                runKey = candidate.materialKey;
            }
            ++runCount;
        }

        flush();
        return true;
    }
};

} // namespace falkana::gameplay
