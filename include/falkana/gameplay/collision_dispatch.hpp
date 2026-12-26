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


struct CollisionModeDispatchCallbacks {
    bool modeTransitionGate{}; // GJBaseGameLayer +0x310E blocks types 0x1A/0x29.
    std::function<bool()> canActivate;
    std::function<void()> playerWillSwitchMode;
    std::function<void()> capturePortalPosition;
    std::function<void(int modeId, bool)> switchToFlyMode;
    std::function<void(int modeId)> switchedToMode;
    std::function<void()> modeDidChange;
    std::function<void()> switchToRollMode;
    std::function<void()> switchToRobotMode;
    std::function<void()> switchToSpiderMode;
    std::function<void()> playShine;
    std::function<void()> objectCallback5f0;
};

// Mode-portal cases from the original switch. The fly-mode IDs are preserved
// (5, 0x13, 0x1A, 0x29); all mode paths preserve callback ordering.
[[nodiscard]] bool dispatchModeCollisionObject(
    int objectType, const CollisionModeDispatchCallbacks& callbacks);

} // namespace falkana::gameplay
