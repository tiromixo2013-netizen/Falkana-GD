#include "falkana/gameplay/state_trigger_queue.hpp"
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<StateTriggerQueueEntry> entries{
        {10, 2}, {11, 4}, {12, 5}, {13, 8}
    };
    auto result = StateTriggerQueue::removeExpired(entries, 5);
    assert(result.removedCount == 2);
    assert(result.remainingCount == 2);
    assert(entries[0].handle == 12 && entries[0].triggerIndex == 5);
    assert(entries[1].handle == 13 && entries[1].triggerIndex == 8);

    result = StateTriggerQueue::removeExpired(entries, 5);
    assert(result.removedCount == 0 && result.remainingCount == 2);

    result = StateTriggerQueue::removeExpired(entries, 9);
    assert(result.removedCount == 2 && result.remainingCount == 0);

    result = StateTriggerQueue::removeExpired(entries, 9);
    assert(result.removedCount == 0 && result.remainingCount == 0);
}
