#include "falkana/gameplay/collision_dispatch.hpp"
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<int> calls;
    ImmediateCollisionDispatchCallbacks cb;
    cb.bumpPlayer = [&] { calls.push_back(1); };
    cb.gravBumpPlayer = [&] { calls.push_back(2); };
    cb.playerTouchedRing = [&] { calls.push_back(3); };
    cb.playerTouchedTrigger = [&] { calls.push_back(4); };
    cb.collidedWithSlope = [&] { calls.push_back(5); };
    cb.touchedObject = [&] { calls.push_back(6); };
    cb.refreshPlayerBounds = [&] { calls.push_back(7); };

    for (int type : {8, 9, 0x22, 0x2c}) {
        calls.clear();
        assert(dispatchImmediateCollisionObject(type, cb));
        assert((calls == std::vector<int>{1}));
    }
    calls.clear();
    assert(dispatchImmediateCollisionObject(10, cb));
    assert((calls == std::vector<int>{2}));

    for (int type : {0xb, 0xc, 0xd, 0x1d, 0x20, 0x23, 0x24, 0x25, 0x26, 0x2b}) {
        calls.clear();
        assert(dispatchImmediateCollisionObject(type, cb));
        assert((calls == std::vector<int>{3}));
    }
    for (int type : {0x14, 0x2d}) {
        calls.clear();
        assert(dispatchImmediateCollisionObject(type, cb));
        assert((calls == std::vector<int>{4}));
    }
    calls.clear();
    assert(dispatchImmediateCollisionObject(0x19, cb));
    assert((calls == std::vector<int>{5, 7}));

    calls.clear();
    assert(dispatchImmediateCollisionObject(0x28, cb));
    assert((calls == std::vector<int>{6}));

    calls.clear();
    assert(dispatchImmediateCollisionObject(0x2e, cb));
    assert((calls == std::vector<int>{3, 7}));

    calls.clear();
    assert(!dispatchImmediateCollisionObject(3, cb));
    assert(!dispatchImmediateCollisionObject(0x27, cb));
    assert(!dispatchImmediateCollisionObject(0x7f, cb));
    assert(calls.empty());


    // Flip portals: +0xC0 capture, flip, shine, vtable +0x5C0, then event.
    std::vector<int> portalCalls;
    CollisionPortalDispatchCallbacks portal;
    portal.canActivate = [&] { portalCalls.push_back(1); return true; };
    portal.capturePortalPosition = [&] { portalCalls.push_back(2); };
    portal.toggleFlipped = [&](bool flipped, bool value) {
        portalCalls.push_back(flipped ? 3 : 4);
        assert(value);
    };
    portal.togglePlayerScale = [&](bool mini, bool value) {
        portalCalls.push_back(mini ? 4 : 3);
        assert(value);
    };
    portal.playShine = [&] { portalCalls.push_back(5); };
    portal.objectCallback5c0 = [&] { portalCalls.push_back(6); };
    portal.objectCallback5f0 = [&] { portalCalls.push_back(60); };
    portal.gameEvent = [&](int id) { portalCalls.push_back(id); };
    portal.portalBoolean = true;

    assert(dispatchPortalCollisionObject(0xe, portal));
    assert((portalCalls == std::vector<int>{1, 2, 3, 5, 6, 0x35}));
    portalCalls.clear();
    assert(dispatchPortalCollisionObject(0xf, portal));
    assert((portalCalls == std::vector<int>{1, 2, 4, 5, 6, 0x36}));

    // Editor gate blocks flip portals before canBeActivatedByPlayer.
    portalCalls.clear();
    portal.editorPortalGate = true;
    assert(dispatchPortalCollisionObject(0xe, portal));
    assert(portalCalls.empty());
    portal.editorPortalGate = false;

    // Scale portals use the different GameObject vtable +0x5F0 callback.
    portalCalls.clear();
    assert(dispatchPortalCollisionObject(0x11, portal));
    assert((portalCalls == std::vector<int>{1, 2, 3, 5, 60, 0x37}));
    portalCalls.clear();
    assert(dispatchPortalCollisionObject(0x12, portal));
    assert((portalCalls == std::vector<int>{1, 2, 4, 5, 60, 0x38}));

    portalCalls.clear();
    portal.canActivate = [&] { portalCalls.push_back(1); return false; };
    assert(dispatchPortalCollisionObject(0x11, portal));
    assert((portalCalls == std::vector<int>{1}));
    assert(!dispatchPortalCollisionObject(0x13, portal));


    // Mode portals preserve pre-switch, mode action, shine, +0x5F0 order.
    std::vector<int> modeCalls;
    CollisionModeDispatchCallbacks mode;
    mode.canActivate = [&] { modeCalls.push_back(1); return true; };
    mode.playerWillSwitchMode = [&] { modeCalls.push_back(2); };
    mode.capturePortalPosition = [&] { modeCalls.push_back(3); };
    mode.switchToFlyMode = [&](int id, bool instant) { assert(!instant); modeCalls.push_back(100 + id); };
    mode.switchedToMode = [&](int id) { modeCalls.push_back(200 + id); };
    mode.modeDidChange = [&] { modeCalls.push_back(4); };
    mode.switchToRollMode = [&] { modeCalls.push_back(5); };
    mode.switchToRobotMode = [&] { modeCalls.push_back(6); };
    mode.switchToSpiderMode = [&] { modeCalls.push_back(7); };
    mode.playShine = [&] { modeCalls.push_back(8); };
    mode.objectCallback5f0 = [&] { modeCalls.push_back(9); };

    for (int id : {5, 0x13, 0x1a, 0x29}) {
        modeCalls.clear();
        assert(dispatchModeCollisionObject(id, mode));
        assert((modeCalls == std::vector<int>{1, 2, 100 + id, 8, 9}));
    }
    modeCalls.clear();
    mode.modeTransitionGate = true;
    assert(dispatchModeCollisionObject(0x1a, mode));
    assert(dispatchModeCollisionObject(0x29, mode));
    assert(modeCalls.empty());
    mode.modeTransitionGate = false;

    modeCalls.clear();
    assert(dispatchModeCollisionObject(6, mode));
    assert((modeCalls == std::vector<int>{1, 2, 3, 206, 4, 8, 9}));
    modeCalls.clear();
    assert(dispatchModeCollisionObject(0x10, mode));
    assert((modeCalls == std::vector<int>{1, 2, 5, 8, 9}));
    modeCalls.clear();
    assert(dispatchModeCollisionObject(0x1b, mode));
    assert((modeCalls == std::vector<int>{1, 2, 6, 8, 9}));
    modeCalls.clear();
    assert(dispatchModeCollisionObject(0x21, mode));
    assert((modeCalls == std::vector<int>{1, 2, 7, 8, 9}));
    modeCalls.clear();
    mode.canActivate = [&] { modeCalls.push_back(1); return false; };
    assert(dispatchModeCollisionObject(6, mode));
    assert((modeCalls == std::vector<int>{1}));
    assert(!dispatchModeCollisionObject(0x20, mode));


    // Gravity portals: layer state gate, capture, flip, shine, +0x5F0, event.
    std::vector<int> gravityCalls;
    bool gravityInverted = false;
    CollisionGravityDispatchCallbacks gravity;
    gravity.canActivate = [&] { gravityCalls.push_back(1); return true; };
    gravity.playerGravityInverted = [&] { return gravityInverted; };
    gravity.portalBoolean = [] { return false; };
    gravity.gravityExtraFlag = [&] { gravityCalls.push_back(3); return true; };
    gravity.setLayerGravityState = [&](bool value) { gravityCalls.push_back(value ? 2 : 20); };
    gravity.capturePortalPosition = [&] { gravityCalls.push_back(4); };
    gravity.flipGravity = [&](bool inverted, std::optional<bool> extra) {
        gravityCalls.push_back(inverted ? 5 : 50);
        assert(extra.has_value() && *extra);
    };
    gravity.playShine = [&] { gravityCalls.push_back(6); };
    gravity.objectCallback5f0 = [&] { gravityCalls.push_back(7); };
    gravity.gameEvent = [&](int id) { gravityCalls.push_back(id); };
    assert(dispatchGravityCollisionObject(3, gravity));
    assert((gravityCalls == std::vector<int>{1, 2, 4, 3, 5, 6, 7, 0x32}));
    gravityCalls.clear();
    gravityInverted = true;
    assert(dispatchGravityCollisionObject(4, gravity));
    assert((gravityCalls == std::vector<int>{1, 20, 4, 3, 50, 6, 7, 0x33}));
    gravityCalls.clear();
    assert(dispatchGravityCollisionObject(0x2a, gravity));
    assert((gravityCalls == std::vector<int>{1, 20, 4, 3, 50, 6, 7, 0x34}));
    gravityCalls.clear();
    gravity.portalBoolean = [] { return true; };
    gravity.flipGravity = [&](bool inverted, std::optional<bool> extra) {
        gravityCalls.push_back(inverted ? 5 : 50);
        assert(extra.has_value() && *extra); // +0x404=true preserves successful activation as true.
    };
    assert(dispatchGravityCollisionObject(3, gravity));
    assert((gravityCalls == std::vector<int>{1, 4, 5, 6, 7, 0x32}));
    assert(!dispatchGravityCollisionObject(0x29, gravity));

    // Teleport event is emitted before teleport; bounds refresh follows it.
    std::vector<int> teleportCalls;
    CollisionTeleportDispatchCallbacks teleport;
    teleport.canActivate = [&] { teleportCalls.push_back(1); return true; };
    teleport.gameEvent = [&](int id) { teleportCalls.push_back(id); };
    teleport.teleportPlayer = [&] { teleportCalls.push_back(2); };
    teleport.refreshPlayerBounds = [&] { teleportCalls.push_back(3); };
    assert(dispatchTeleportCollisionObject(0x1c, teleport));
    assert((teleportCalls == std::vector<int>{1, 0x3b, 2, 3}));
    assert(!dispatchTeleportCollisionObject(0x1d, teleport));

    // Coin: effect, +0x5C0, destroy, unique check/pickup, then event.
    std::vector<int> triggerCalls;
    CollisionTriggerDispatchCallbacks trigger;
    trigger.effectCallback500 = [&] { triggerCalls.push_back(1); };
    trigger.objectCallback5c0 = [&] { triggerCalls.push_back(2); };
    trigger.destroyObject = [&] { triggerCalls.push_back(3); };
    trigger.hasUniqueCoin = [&] { triggerCalls.push_back(4); return false; };
    trigger.pickupItem = [&] { triggerCalls.push_back(5); };
    trigger.gameEvent = [&](int id) { triggerCalls.push_back(id); };
    assert(dispatchTriggerCollisionObject(0x16, trigger));
    assert((triggerCalls == std::vector<int>{1, 2, 3, 4, 5, 0x3e}));

    // Spawn trigger runs its one-shot body only once, but always calls +0x5C0/destroy.
    triggerCalls.clear();
    bool alreadyTriggered = false;
    trigger.hasBeenTriggered = [&] { triggerCalls.push_back(10); return alreadyTriggered; };
    trigger.storeTriggeredId = [&] { triggerCalls.push_back(11); alreadyTriggered = true; };
    trigger.isSpawnTriggerType4f4 = [&] { triggerCalls.push_back(12); return true; };
    trigger.updateRemapKeys = [&] { triggerCalls.push_back(13); };
    assert(dispatchTriggerCollisionObject(0x1e, trigger));
    assert((triggerCalls == std::vector<int>{10, 11, 12, 13, 1, 0x3f, 2, 3}));
    triggerCalls.clear();
    assert(dispatchTriggerCollisionObject(0x1e, trigger));
    assert((triggerCalls == std::vector<int>{10, 2, 3}));

    // Consumption: editor gate blocks all; triggered IDs skip one-shot actions.
    triggerCalls.clear();
    trigger.editorCoinGate = true;
    assert(dispatchTriggerCollisionObject(0x1f, trigger));
    assert(triggerCalls.empty());
    trigger.editorCoinGate = false;
    assert(dispatchTriggerCollisionObject(0x1f, trigger));
    assert((triggerCalls == std::vector<int>{10, 2, 3}));
    assert(!dispatchTriggerCollisionObject(0x20, trigger));

    // Missing adapter callbacks are valid: the dispatcher remains null-safe.
    assert(dispatchImmediateCollisionObject(8, {}));
    assert(dispatchImmediateCollisionObject(0x19, {}));


    // Dual-mode portals: +0x17 brackets toggleDualMode with transient +0xA78;
    // +0x18 performs the inverse toggle without touching that transient flag.
    std::vector<int> dualCalls;
    CollisionDualModeDispatchCallbacks dual;
    dual.canActivate = [&] { dualCalls.push_back(1); return true; };
    dual.capturePortalPosition = [&] { dualCalls.push_back(2); };
    dual.setTransientDualModeFlag = [&](bool enabled) {
        dualCalls.push_back(enabled ? 3 : 4);
    };
    dual.toggleDualMode = [&](bool enabled) {
        dualCalls.push_back(enabled ? 5 : 6);
    };
    dual.playShine = [&] { dualCalls.push_back(7); };
    dual.objectCallback5c0 = [&] { dualCalls.push_back(8); };
    dual.gameEvent = [&](int id) { dualCalls.push_back(id); };

    assert(dispatchDualModeCollisionObject(0x17, dual));
    assert((dualCalls == std::vector<int>{1, 2, 3, 5, 4, 7, 8, 0x39}));
    dualCalls.clear();
    assert(dispatchDualModeCollisionObject(0x18, dual));
    assert((dualCalls == std::vector<int>{1, 2, 6, 7, 8, 0x3a}));
    dualCalls.clear();
    dual.canActivate = [&] { dualCalls.push_back(1); return false; };
    assert(dispatchDualModeCollisionObject(0x17, dual));
    assert((dualCalls == std::vector<int>{1}));
    assert(!dispatchDualModeCollisionObject(0x16, dual));

}
