#pragma once

#include <functional>
#include <vector>

namespace falkana::gameplay {

// Source-level orchestration port of the verified base implementation
// GJBaseGameLayer::toggleGroupTriggered(int, bool, vector<int> const&, int, int)
// at ELF VA 0x0085d5a4 (108 bytes).
//
// The concrete receiver's virtual override is deliberately represented by a
// callback. This preserves the base call/redispatch order without treating an
// Axmol Node as a RobTop GJBaseGameLayer.
struct Gd22ToggleGroupTriggeredCallbacks final {
    std::function<void(int, bool)> toggleGroup;
    std::function<void(int, bool, const std::vector<int>&, int, int)> redispatch;
};

inline bool gd22ToggleGroupTriggered(
    int groupId,
    bool enabled,
    const std::vector<int>& groupIds,
    int mode,
    int source,
    const Gd22ToggleGroupTriggeredCallbacks& callbacks) {
    if (!callbacks.toggleGroup || (enabled && !callbacks.redispatch))
        return false;

    callbacks.toggleGroup(groupId, enabled);
    if (enabled)
        callbacks.redispatch(groupId, enabled, groupIds, mode, source);
    return true;
}

} // namespace falkana::gameplay
