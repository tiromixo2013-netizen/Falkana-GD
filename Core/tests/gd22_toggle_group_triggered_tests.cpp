#include "Gd22ToggleGroupTriggered.h"

#include <cassert>
#include <vector>

int main() {
    using namespace falkana::gameplay;

    {
        std::vector<int> calls;
        const std::vector<int> groups{4, 9, 12};
        Gd22ToggleGroupTriggeredCallbacks callbacks{
            [&](int id, bool enabled) {
                assert(id == 7 && enabled);
                calls.push_back(1);
            },
            [&](int id, bool enabled, const std::vector<int>& ids, int mode, int source) {
                assert(id == 7 && enabled);
                assert(&ids == &groups);
                assert((ids == std::vector<int>{4, 9, 12}));
                assert(mode == 2 && source == 5);
                calls.push_back(2);
            }
        };
        assert(gd22ToggleGroupTriggered(7, true, groups, 2, 5, callbacks));
        assert((calls == std::vector<int>{1, 2}));
    }

    {
        std::vector<int> calls;
        Gd22ToggleGroupTriggeredCallbacks callbacks{
            [&](int id, bool enabled) {
                assert(id == 3 && !enabled);
                calls.push_back(1);
            },
            {}
        };
        assert(gd22ToggleGroupTriggered(3, false, {}, 0, 0, callbacks));
        assert((calls == std::vector<int>{1}));
    }

    {
        unsigned calls = 0;
        Gd22ToggleGroupTriggeredCallbacks callbacks{
            [&](int, bool) { ++calls; },
            {}
        };
        assert(!gd22ToggleGroupTriggered(1, true, {}, 0, 0, callbacks));
        assert(calls == 0); // reject before any side effect
    }

    return 0;
}
