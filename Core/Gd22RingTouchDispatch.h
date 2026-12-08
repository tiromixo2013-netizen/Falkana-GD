#pragma once

#include <functional>

namespace falkana::gameplay {

// Exact branch/order model for GJBaseGameLayer::playerTouchedRing()
// (ELF 0x88b68c, 168 bytes). Its slot 0x710 resolves on RingObject to
// RingObject::powerOnObject(int), with the argument loaded from layer +976.
struct Gd22RingTouchState {
    bool registeredAt760 = false; // RingObject byte +760
    bool disabledAt1820 = false; // RingObject byte +1820
};

struct Gd22RingTouchCallbacks {
    std::function<void()> registerStateObject;
    std::function<void(int, int, int)> gameEventTriggered;
    std::function<void()> addToTouchedRings;
    std::function<void(int)> powerOnObject;
    std::function<bool()> playerIsFlying;
    std::function<void(bool)> ringJump;
};

// Returns true only when the original flow reaches ringJump. The exact
// powerOnObject argument is supplied from GJBaseGameLayer byte offset +976.
inline bool gd22PlayerTouchedRing(
    const Gd22RingTouchState& ring,
    int powerOnObjectArgumentAt976,
    const Gd22RingTouchCallbacks& callbacks) {
    if (!callbacks.registerStateObject ||
        !callbacks.gameEventTriggered ||
        !callbacks.addToTouchedRings ||
        !callbacks.powerOnObject ||
        !callbacks.playerIsFlying ||
        !callbacks.ringJump) {
        return false;
    }

    if (!ring.registeredAt760) {
        callbacks.registerStateObject();
        callbacks.gameEventTriggered(7, 0, 0);
    }

    callbacks.addToTouchedRings();
    callbacks.powerOnObject(powerOnObjectArgumentAt976);

    if (callbacks.playerIsFlying()) {
        return false;
    }
    if (ring.disabledAt1820) {
        return false;
    }

    callbacks.ringJump(false);
    return true;
}

} // namespace falkana::gameplay