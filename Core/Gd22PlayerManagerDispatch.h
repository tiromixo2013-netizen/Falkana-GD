#pragma once

#include <functional>

namespace falkana::gameplay {

// Exact forwarding contracts from Geometry Dash 2.2081 Android ARM64:
// PlayerObject::updateInternalActions(float), ELF 0x00631f4c, 12 bytes;
// PlayerObject::gameEventTriggered(int,int), ELF 0x00623f78, 24 bytes.
using Gd22ActionManagerUpdate = std::function<void(float, bool)>;
using Gd22LayerGameEvent = std::function<void(int eventId, int playerId, int extra)>;

inline bool gd22UpdatePlayerInternalActions(
    float delta,
    const Gd22ActionManagerUpdate& updateActionManager) {
    if (!updateActionManager)
        return false;
    updateActionManager(delta, false);
    return true;
}

inline bool gd22DispatchPlayerGameEvent(
    bool hasGameLayer,
    int playerId,
    int eventId,
    int extra,
    const Gd22LayerGameEvent& dispatch) {
    if (!hasGameLayer)
        return false;
    if (!dispatch)
        return false;
    dispatch(eventId, playerId, extra);
    return true;
}

} // namespace falkana::gameplay
