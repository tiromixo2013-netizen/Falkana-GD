#pragma once
#include <functional>

namespace falkana::gameplay {

// Executable first slice of GJBaseGameLayer::collisionCheckObjects.
// Call only after the candidate has passed canTouchObject and geometry tests.
struct ImmediateCollisionDispatchCallbacks {
    std::function<void()> bumpPlayer;
    std::function<void()> gravBumpPlayer;
    std::function<void()> playerTouchedRing;
    std::function<void()> playerTouchedTrigger;
    std::function<void()> collidedWithSlope;
    std::function<void()> touchedObject;
    std::function<void()> refreshPlayerBounds;
};

// Returns true when this object type was handled by this implemented slice.
// The callback sequence preserves the Android 2.2081 switch order.
[[nodiscard]] bool dispatchImmediateCollisionObject(
    int objectType, const ImmediateCollisionDispatchCallbacks& callbacks);

} // namespace falkana::gameplay
