#pragma once

#include <functional>

namespace falkana::gameplay {

// Exact branch/order model for GJBaseGameLayer::playerTouchedRing()
// (ELF 0x88b68c, 168 bytes). Slot 0x710 is intentionally exposed as an
// opaque callback: the shared virtual identity is not semantically named.
struct Gd22RingTouchState {
    bool registeredAt760 = false; // RingObject byte +760
    bool disabledAt1820 = false; // RingObject byte +1820
};

struct Gd22RingTouchCallbacks {
    std::function<void()> registerStateObject;
    std::function<void(int, int, int)> gameEventTriggered;
    std::function<void()> addToTouchedRings;
    std::function<void()> invokeVirtual710;
    std::function<bool()> playerIsFlying;
    std::function<void()> ringJump;
};

// Returns true only when the original flow reaches ringJump. All callbacks
// are required: a missing callback rejects the operation before side effects.
inline bool gd22PlayerTouchedRing(
    const Gd22RingTouchState& ring,
    const Gd22RingTouchCallbacks& callbacks) {
    if (!callbacks.registerStateObject ||
        !callbacks.gameEventTriggered ||
        !callbacks.addToTouchedRings ||
        !callbacks.invokeVirtual710 ||
        !callbacks.playerIsFlying ||
        !callbacks.ringJump) {
        return false;
    }

    if (!ring.registeredAt760) {
        callbacks.registerStateObject();
        callbacks.gameEventTriggered(7, 0, 0);
    }

    callbacks.addToTouchedRings();
    callbacks.invokeVirtual710();

    if (callbacks.playerIsFlying()) {
        return false;
    }
    if (ring.disabledAt1820) {
        return false;
    }

    callbacks.ringJump();
    return true;
}

} // namespace falkana::gameplay
