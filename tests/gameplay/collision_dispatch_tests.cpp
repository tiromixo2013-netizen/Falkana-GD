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

    // Missing adapter callbacks are valid: the dispatcher remains null-safe.
    assert(dispatchImmediateCollisionObject(8, {}));
    assert(dispatchImmediateCollisionObject(0x19, {}));
}
