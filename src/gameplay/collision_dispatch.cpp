#include "falkana/gameplay/collision_dispatch.hpp"

namespace falkana::gameplay {

bool dispatchImmediateCollisionObject(
    int objectType, const ImmediateCollisionDispatchCallbacks& callbacks) {
    switch (objectType) {
    case 8:
    case 9:
    case 0x22:
    case 0x2c:
        if (callbacks.bumpPlayer) callbacks.bumpPlayer();
        return true;

    case 10:
        if (callbacks.gravBumpPlayer) callbacks.gravBumpPlayer();
        return true;

    case 0xb:
    case 0xc:
    case 0xd:
    case 0x1d:
    case 0x20:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x2b:
        if (callbacks.playerTouchedRing) callbacks.playerTouchedRing();
        return true;

    case 0x14:
    case 0x2d:
        if (callbacks.playerTouchedTrigger) callbacks.playerTouchedTrigger();
        return true;

    case 0x19:
        if (callbacks.collidedWithSlope) callbacks.collidedWithSlope();
        if (callbacks.refreshPlayerBounds) callbacks.refreshPlayerBounds();
        return true;

    case 0x28:
        if (callbacks.touchedObject) callbacks.touchedObject();
        return true;

    case 0x2e:
        if (callbacks.playerTouchedRing) callbacks.playerTouchedRing();
        if (callbacks.refreshPlayerBounds) callbacks.refreshPlayerBounds();
        return true;

    default:
        return false;
    }
}


bool dispatchPortalCollisionObject(
    int objectType, const CollisionPortalDispatchCallbacks& callbacks) {
    switch (objectType) {
    case 0xe:
    case 0xf: {
        if (callbacks.editorPortalGate) return true;
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.capturePortalPosition) callbacks.capturePortalPosition();
        if (callbacks.toggleFlipped) {
            callbacks.toggleFlipped(objectType == 0xe, callbacks.portalBoolean);
        }
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5c0) callbacks.objectCallback5c0();
        if (callbacks.gameEvent) callbacks.gameEvent(objectType == 0xe ? 0x35 : 0x36);
        return true;
    }
    case 0x11:
    case 0x12:
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.capturePortalPosition) callbacks.capturePortalPosition();
        if (callbacks.togglePlayerScale) {
            callbacks.togglePlayerScale(objectType == 0x12, callbacks.portalBoolean);
        }
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5f0) callbacks.objectCallback5f0();
        if (callbacks.gameEvent) callbacks.gameEvent(objectType == 0x11 ? 0x37 : 0x38);
        return true;
    default:
        return false;
    }
}


bool dispatchModeCollisionObject(
    int objectType, const CollisionModeDispatchCallbacks& callbacks) {
    switch (objectType) {
    case 5:
    case 0x13:
    case 0x1a:
    case 0x29: {
        if ((objectType == 0x1a || objectType == 0x29) &&
            callbacks.modeTransitionGate) return true;
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.playerWillSwitchMode) callbacks.playerWillSwitchMode();
        if (callbacks.switchToFlyMode) callbacks.switchToFlyMode(objectType, false);
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5f0) callbacks.objectCallback5f0();
        return true;
    }
    case 6:
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.playerWillSwitchMode) callbacks.playerWillSwitchMode();
        if (callbacks.capturePortalPosition) callbacks.capturePortalPosition();
        if (callbacks.switchedToMode) callbacks.switchedToMode(6);
        if (callbacks.modeDidChange) callbacks.modeDidChange();
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5f0) callbacks.objectCallback5f0();
        return true;
    case 0x10:
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.playerWillSwitchMode) callbacks.playerWillSwitchMode();
        if (callbacks.switchToRollMode) callbacks.switchToRollMode();
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5f0) callbacks.objectCallback5f0();
        return true;
    case 0x1b:
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.playerWillSwitchMode) callbacks.playerWillSwitchMode();
        if (callbacks.switchToRobotMode) callbacks.switchToRobotMode();
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5f0) callbacks.objectCallback5f0();
        return true;
    case 0x21:
        if (!callbacks.canActivate || !callbacks.canActivate()) return true;
        if (callbacks.playerWillSwitchMode) callbacks.playerWillSwitchMode();
        if (callbacks.switchToSpiderMode) callbacks.switchToSpiderMode();
        if (callbacks.playShine) callbacks.playShine();
        if (callbacks.objectCallback5f0) callbacks.objectCallback5f0();
        return true;
    default:
        return false;
    }
}


bool dispatchGravityCollisionObject(
    int objectType, const CollisionGravityDispatchCallbacks& cb) {
    if (objectType != 3 && objectType != 4 && objectType != 0x2a) return false;
    if (!cb.canActivate || !cb.canActivate()) return true;
    const bool portal = cb.portalBoolean ? cb.portalBoolean() : false;
    bool inverted = objectType == 3;
    if (objectType == 0x2a) {
        inverted = !(cb.playerGravityInverted && cb.playerGravityInverted());
    }
    if (!portal) {
        if (objectType == 3 && cb.playerGravityInverted &&
            !cb.playerGravityInverted() && cb.setLayerGravityState) cb.setLayerGravityState(true);
        if (objectType == 4 && cb.playerGravityInverted &&
            cb.playerGravityInverted() && cb.setLayerGravityState) cb.setLayerGravityState(false);
        if (objectType == 0x2a && cb.setLayerGravityState) cb.setLayerGravityState(inverted);
    }
    if (cb.capturePortalPosition) cb.capturePortalPosition();
    // The original only reads GameObject +0x4FE when +0x404 is false.
    // When +0x404 is true, the original keeps the successful activation
    // result (true) as flipGravity's second bool; it does not omit the value.
    const std::optional<bool> extra = portal
        ? std::optional<bool>{true}
        : (cb.gravityExtraFlag
            ? std::optional<bool>{cb.gravityExtraFlag()} : std::nullopt);
    if (cb.flipGravity) cb.flipGravity(inverted, extra);
    if (cb.playShine) cb.playShine();
    if (cb.objectCallback5f0) cb.objectCallback5f0();
    if (cb.gameEvent) cb.gameEvent(objectType == 3 ? 0x32 : objectType == 4 ? 0x33 : 0x34);
    return true;
}

bool dispatchTeleportCollisionObject(
    int objectType, const CollisionTeleportDispatchCallbacks& cb) {
    if (objectType != 0x1c) return false;
    if (!cb.canActivate || !cb.canActivate()) return true;
    if (cb.gameEvent) cb.gameEvent(0x3b);
    if (cb.teleportPlayer) cb.teleportPlayer();
    if (cb.refreshPlayerBounds) cb.refreshPlayerBounds();
    return true;
}

bool dispatchTriggerCollisionObject(
    int objectType, const CollisionTriggerDispatchCallbacks& cb) {
    if (objectType != 0x16 && objectType != 0x1e && objectType != 0x1f) return false;
    if (objectType == 0x16) {
        if (cb.editorCoinGate) return true;
        if (cb.effectCallback500) cb.effectCallback500();
        if (cb.objectCallback5c0) cb.objectCallback5c0();
        if (cb.destroyObject) cb.destroyObject();
        if ((!cb.hasUniqueCoin || !cb.hasUniqueCoin()) && cb.pickupItem) cb.pickupItem();
        if (cb.gameEvent) cb.gameEvent(0x3e);
        return true;
    }
    if (objectType == 0x1e) {
        if (!cb.hasBeenTriggered || !cb.hasBeenTriggered()) {
            if (cb.storeTriggeredId) cb.storeTriggeredId();
            if (cb.isSpawnTriggerType4f4 && cb.isSpawnTriggerType4f4() &&
                cb.updateRemapKeys) cb.updateRemapKeys();
            if (cb.effectCallback500) cb.effectCallback500();
            if (cb.gameEvent) cb.gameEvent(0x3f);
        }
        if (cb.objectCallback5c0) cb.objectCallback5c0();
        if (cb.destroyObject) cb.destroyObject();
        return true;
    }
    if (cb.editorCoinGate) return true;
    if (!cb.hasBeenTriggered || !cb.hasBeenTriggered()) {
        if (cb.storeTriggeredId) cb.storeTriggeredId();
        if (cb.effectCallback500) cb.effectCallback500();
        if ((!cb.hasUniqueCoin || !cb.hasUniqueCoin()) && cb.pickupItem) cb.pickupItem();
        if (cb.gameEvent) cb.gameEvent(0x3e);
    }
    if (cb.objectCallback5c0) cb.objectCallback5c0();
    if (cb.destroyObject) cb.destroyObject();
    return true;
}


bool dispatchDualModeCollisionObject(
    int objectType, const CollisionDualModeDispatchCallbacks& cb) {
    if (objectType != 0x17 && objectType != 0x18) return false;
    if (!cb.canActivate || !cb.canActivate()) return true;

    if (cb.capturePortalPosition) cb.capturePortalPosition();
    const bool enabled = objectType == 0x17;
    if (enabled && cb.setTransientDualModeFlag)
        cb.setTransientDualModeFlag(true);
    if (cb.toggleDualMode) cb.toggleDualMode(enabled);
    if (enabled && cb.setTransientDualModeFlag)
        cb.setTransientDualModeFlag(false);
    if (cb.playShine) cb.playShine();
    if (cb.objectCallback5c0) cb.objectCallback5c0();
    if (cb.gameEvent) cb.gameEvent(enabled ? 0x39 : 0x3a);
    return true;
}

} // namespace falkana::gameplay
