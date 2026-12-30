#pragma once
#include <functional>
#include <optional>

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


struct CollisionGravityDispatchCallbacks {
    std::function<bool()> canActivate;
    std::function<bool()> playerGravityInverted;
    std::function<bool()> portalBoolean; // GameObject +0x404
    std::function<bool()> gravityExtraFlag; // GameObject +0x4FE; read only when +0x404 is false
    std::function<void(bool)> setLayerGravityState; // GJBaseGameLayer vtable +0x598
    std::function<void()> capturePortalPosition; // GameObject vtable +0xC0
    std::function<void(bool inverted, std::optional<bool> extraFlag)> flipGravity;
    std::function<void()> playShine;
    std::function<void()> objectCallback5f0;
    std::function<void(int eventId)> gameEvent;
};

// Gravity object types 3, 4 and 0x2A.
[[nodiscard]] bool dispatchGravityCollisionObject(
    int objectType, const CollisionGravityDispatchCallbacks& callbacks);

struct CollisionTeleportDispatchCallbacks {
    std::function<bool()> canActivate;
    std::function<void(int eventId)> gameEvent;
    std::function<void()> teleportPlayer;
    std::function<void()> refreshPlayerBounds;
};
[[nodiscard]] bool dispatchTeleportCollisionObject(
    int objectType, const CollisionTeleportDispatchCallbacks& callbacks);

struct CollisionTriggerDispatchCallbacks {
    bool editorCoinGate{}; // GJBaseGameLayer +0x3250 blocks coin/consumption paths.
    std::function<bool()> hasBeenTriggered;
    std::function<void()> storeTriggeredId;
    std::function<bool()> isSpawnTriggerType4f4;
    std::function<void()> updateRemapKeys;
    std::function<void()> effectCallback500;
    std::function<void()> objectCallback5c0;
    std::function<void()> destroyObject;
    std::function<bool()> hasUniqueCoin;
    std::function<void()> pickupItem;
    std::function<void(int eventId)> gameEvent;
};
// Types 0x16 (coin), 0x1E (spawn), and 0x1F (consumption).
[[nodiscard]] bool dispatchTriggerCollisionObject(
    int objectType, const CollisionTriggerDispatchCallbacks& callbacks);


struct CollisionDualModeDispatchCallbacks {
    std::function<bool()> canActivate;
    std::function<void()> capturePortalPosition; // GameObject +0xC0 -> PlayerObject +0x9D8/+0xA50.
    std::function<void(bool)> setTransientDualModeFlag; // GJBaseGameLayer +0xE00 +0xA78.
    std::function<void(bool enabled)> toggleDualMode;
    std::function<void()> playShine;
    std::function<void()> objectCallback5c0;
    std::function<void(int eventId)> gameEvent;
};
// Dual-mode portal cases 0x17/0x18. Type 0x17 brackets toggleDualMode
// with the transient +0xA78 flag; type 0x18 does not set that flag.
[[nodiscard]] bool dispatchDualModeCollisionObject(
    int objectType, const CollisionDualModeDispatchCallbacks& callbacks);

} // namespace falkana::gameplay
