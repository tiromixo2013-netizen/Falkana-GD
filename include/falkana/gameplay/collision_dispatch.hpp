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


struct CollisionPortalDispatchCallbacks {
    bool editorPortalGate{}; // GJBaseGameLayer +0x310C != 0 blocks types 0x0E/0x0F.
    bool portalBoolean{};    // GameObject +0x404.
    std::function<bool()> canActivate;
    std::function<void()> capturePortalPosition; // object vtable +0xC0 -> player +0x9D8/+0xA50
    std::function<void(bool flipped, bool portalBoolean)> toggleFlipped;
    std::function<void(bool mini, bool portalBoolean)> togglePlayerScale;
    std::function<void()> playShine;
    std::function<void()> objectCallback5f0; // Keep distinct from +0x5C0.
    std::function<void()> objectCallback5c0;
    std::function<void(int eventId)> gameEvent;
};

// Exact switch ordering for flip portals (0x0E/0x0F) and scale portals
// (0x11/0x12), after collision geometry and canTouchObject have passed.
[[nodiscard]] bool dispatchPortalCollisionObject(
    int objectType, const CollisionPortalDispatchCallbacks& callbacks);

} // namespace falkana::gameplay
