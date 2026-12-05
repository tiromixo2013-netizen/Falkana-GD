#include "Gd22TriggeredIdRegistry.h"

#include <cassert>
#include <vector>

int main() {
    using falkana::gameplay::Gd22TriggeredIdRegistry;
    Gd22TriggeredIdRegistry registry;

    assert(registry.empty());
    assert(registry.size() == 0);
    assert(!registry.contains(7, 12));

    // The key is the ordered pair, not one object ID and not a player ID.
    assert(registry.insert(7, 12));
    assert(registry.contains(7, 12));
    assert(!registry.contains(7, 13));
    assert(!registry.contains(8, 12));
    assert(registry.size() == 1);

    // Duplicate store is suppressed exactly as in storeTriggeredID.
    assert(!registry.insert(7, 12));
    assert(registry.size() == 1);

    // First and second key positions remain significant.
    assert(registry.insert(12, 7));
    assert(registry.insert(7, 13));
    assert(registry.insert(8, 12));
    assert(registry.size() == 4);

    const std::vector<Gd22TriggeredIdRegistry::Key> expected{
        {7, 12}, {7, 13}, {8, 12}, {12, 7}
    };
    assert(std::vector<Gd22TriggeredIdRegistry::Key>(
        registry.orderedEntries().begin(), registry.orderedEntries().end()) == expected);

    assert(registry.erase(7, 12));
    assert(!registry.contains(7, 12));
    assert(!registry.erase(7, 12));
    assert(registry.size() == 3);

    registry.clear();
    assert(registry.empty());
    assert(registry.size() == 0);
    return 0;
}
