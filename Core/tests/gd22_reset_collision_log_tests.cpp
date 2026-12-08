#include "Gd22ResetCollisionLog.h"

#include <array>
#include <cassert>

struct FakeDictionary {
    int clearCount{0};
    void removeAllObjects() { ++clearCount; }
};

using namespace falkana::gameplay;

int main() {
    FakeDictionary a, b, c, d;
    const std::array<FakeDictionary*, 4> dictionaries{&a, &b, &c, &d};

    Gd22CollisionLogSlots slots{11, 22, 33, 44, 55, 66};
    Gd22ResetCollisionLog::apply(dictionaries, slots, false);

    assert(a.clearCount == 1 && b.clearCount == 1);
    assert(c.clearCount == 1 && d.clearCount == 1);
    assert(slots.slot5cc == 22);
    assert(slots.slot5c8 == 11);
    assert(slots.slot5b8 == -1 && slots.slot5bc == -1);
    assert(slots.slot5c0 == -1 && slots.slot5c4 == -1);

    slots = {101, 202, 303, 404, 505, 606};
    Gd22ResetCollisionLog::apply(dictionaries, slots, true);
    assert(a.clearCount == 2 && b.clearCount == 2);
    assert(c.clearCount == 2 && d.clearCount == 2);
    assert(slots.slot5cc == -1 && slots.slot5c8 == -1);
    assert(slots.slot5b8 == -1 && slots.slot5bc == -1);
    assert(slots.slot5c0 == -1 && slots.slot5c4 == -1);
    return 0;
}
