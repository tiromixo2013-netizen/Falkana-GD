#include "falkana/gameplay/state_trigger_queue.hpp"

namespace falkana::gameplay {

StateTriggerQueueCleanupResult StateTriggerQueue::removeExpired(
    std::vector<StateTriggerQueueEntry>& orderedEntries,
    std::int32_t currentStateIndex) noexcept {
    std::size_t count = 0;
    while (count < orderedEntries.size() &&
           currentStateIndex > orderedEntries[count].triggerIndex) {
        ++count;
    }
    orderedEntries.erase(orderedEntries.begin(),
                         orderedEntries.begin() + static_cast<std::ptrdiff_t>(count));
    return {count, orderedEntries.size()};
}

} // namespace falkana::gameplay
