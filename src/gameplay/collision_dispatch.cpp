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

} // namespace falkana::gameplay
