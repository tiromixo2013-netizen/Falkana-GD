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

    // Missing adapter callbacks are valid: the dispatcher remains null-safe.
    assert(dispatchImmediateCollisionObject(8, {}));
    assert(dispatchImmediateCollisionObject(0x19, {}));
}
