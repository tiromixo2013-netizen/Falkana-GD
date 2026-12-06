#include "Gd22081CCArrayStorageOps.h"

#include <cassert>
#include <cstdint>

using namespace falkana::gd22081::cocos_abi;
using namespace falkana::gd22081::cocos_abi::ccarray;

namespace {
struct TestObject {
    CCObjectPrefix abi{};
    std::uint32_t deleted{0};
};

void deletingDestructor(void* pointer) {
    ++reinterpret_cast<TestObject*>(pointer)->deleted;
}

using Destructor = void (*)(void*);
Destructor vtable[3] = {nullptr, nullptr, deletingDestructor};

void init(TestObject& object) {
    object.abi.vtableAddressPoint = reinterpret_cast<std::uintptr_t>(vtable);
    object.abi.referenceCount = 1;
    object.abi.autoreleasePoolCount = 0;
}
}

int main() {
    TestObject a, b, c, d;
    init(a); init(b); init(c); init(d);

    Storage* storage = create(0);
    assert(storage);
    assert(storage->count == 0 && storage->capacity == 1);
    assert(storage->childIndex == -1);

    assert(appendObject(storage, &a.abi));
    assert(appendObject(storage, &b.abi));
    assert(storage->count == 2 && storage->capacity >= 2);
    assert(a.abi.referenceCount == 2 && b.abi.referenceCount == 2);

    assert(insertObjectAtIndex(storage, &c.abi, 1));
    assert(storage->count == 3);
    assert(reinterpret_cast<Object**>(storage->objects)[1] == &c.abi);
    assert(reinterpret_cast<Object**>(storage->objects)[2] == &b.abi);
    assert(c.abi.referenceCount == 2);

    assert(indexOfObject(storage, &b.abi) == 2);
    assert(containsObject(storage, &a.abi));
    assert(swapObjectsAtIndexes(storage, 0, 2));
    assert(reinterpret_cast<Object**>(storage->objects)[0] == &b.abi);

    assert(removeObject(storage, &c.abi, true));
    assert(c.abi.referenceCount == 1);
    assert(c.deleted == 0);
    assert(storage->count == 2);

    assert(fastRemoveObjectAtIndex(storage, 0));
    assert(b.abi.referenceCount == 1);
    assert(storage->count == 1);

    assert(removeObjectAtIndex(storage, 0, false));
    assert(storage->count == 0);
    assert(reinterpret_cast<Object**>(storage->objects)[0] == &a.abi); // Original helper leaves the stale tail slot untouched.
    assert(a.abi.referenceCount == 2);

    assert(appendObject(storage, &a.abi));
    removeAllObjects(storage);
    assert(a.abi.referenceCount == 2);
    assert(storage->count == 0);

    destroy(storage);
    assert(storage == nullptr);
    return 0;
}
