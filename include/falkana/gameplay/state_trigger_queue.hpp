#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace falkana::gameplay {

struct StateTriggerQueueEntry {
    std::uint64_t handle{};
    std::int32_t triggerIndex{};
};

struct StateTriggerQueueCleanupResult {
    std::size_t removedCount{};
    std::size_t remainingCount{};
};

class StateTriggerQueue {
public:
    // Entries must be in the same ascending order as the original intrusive list.
    static StateTriggerQueueCleanupResult removeExpired(
        std::vector<StateTriggerQueueEntry>& orderedEntries,
        std::int32_t currentStateIndex) noexcept;
};

} // namespace falkana::gameplay
