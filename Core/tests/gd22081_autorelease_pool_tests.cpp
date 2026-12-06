#include "Gd22081AutoreleasePoolAdapter.h"

#include <cassert>
#include <cstddef>
#include <cstdint>

namespace {

using namespace falkana::gd22081::cocos_abi;

struct TestObject {
    CCObjectPrefix base{};
    std::uint32_t deletingDestructorCalls{0};
};

void fakeDeletingDestructor(void* raw) {
    ++static_cast<TestObject*>(raw)->deletingDestructorCalls;
}

void initialize(TestObject& object,
                CCObjectDeletingDestructor* vtable) {
    object.base.vtableAddressPoint = reinterpret_cast<std::uintptr_t>(vtable);
    object.base.referenceCount = 1;
    object.base.autoreleasePoolCount = 0;
}

void testAutoreleaseBalancesRetainAndRelease() {
    CCObjectDeletingDestructor vtable[3] = {nullptr, nullptr, &fakeDeletingDestructor};
    TestObject object{};
    initialize(object, vtable);

    Gd22081AutoreleasePoolAdapter pools;
    assert(pools.autorelease(&object.base) == &object.base);
    assert(object.base.referenceCount == 1);
    assert(object.base.autoreleasePoolCount == 1);
    assert(pools.poolCount() == 1);
    assert(pools.currentObjectCount() == 1);

    pools.finalize();
    assert(object.base.autoreleasePoolCount == 0);
    assert(object.base.referenceCount == 0);
    assert(object.deletingDestructorCalls == 1);
    assert(pools.poolCount() == 1);
    assert(pools.currentObjectCount() == 0);
}

void testNestedPoolDrainsOnlyCurrentPool() {
    CCObjectDeletingDestructor vtable[3] = {nullptr, nullptr, &fakeDeletingDestructor};
    TestObject rootObject{};
    TestObject nestedObject{};
    initialize(rootObject, vtable);
    initialize(nestedObject, vtable);

    Gd22081AutoreleasePoolAdapter pools;
    pools.autorelease(&rootObject.base);
    pools.push();
    pools.autorelease(&nestedObject.base);

    assert(pools.poolCount() == 2);
    assert(pools.currentObjectCount() == 1);

    pools.pop();
    assert(pools.poolCount() == 1);
    assert(pools.currentObjectCount() == 1);
    assert(nestedObject.base.referenceCount == 0);
    assert(nestedObject.deletingDestructorCalls == 1);
    assert(rootObject.base.referenceCount == 1);
    assert(rootObject.deletingDestructorCalls == 0);

    pools.pop(); // Native root pop clears but retains the root pool.
    assert(pools.poolCount() == 1);
    assert(rootObject.base.referenceCount == 0);
    assert(rootObject.deletingDestructorCalls == 1);
}

void testRemoveObjectErasesOnlyCurrentPoolEntriesAndBalancesCounter() {
    CCObjectDeletingDestructor vtable[3] = {nullptr, nullptr, &fakeDeletingDestructor};
    TestObject object{};
    initialize(object, vtable);

    Gd22081AutoreleasePoolAdapter pools;
    pools.autorelease(&object.base);
    pools.push();
    pools.autorelease(&object.base);

    assert(object.base.autoreleasePoolCount == 2);
    assert(pools.currentAutoreleaseCount(&object.base) == 1);

    pools.removeObject(&object.base);
    assert(object.base.autoreleasePoolCount == 1);
    assert(pools.currentObjectCount() == 0);
    assert(pools.currentAutoreleaseCount(&object.base) == 0);
    assert(object.base.referenceCount == 1);
    assert(object.deletingDestructorCalls == 0);

    pools.pop();
    assert(object.base.autoreleasePoolCount == 0);
    assert(object.base.referenceCount == 0);
    assert(object.deletingDestructorCalls == 1);
}

} // namespace

int main() {
    static_assert(offsetof(CCObjectPrefix, referenceCount) == 0x14);
    static_assert(offsetof(CCObjectPrefix, autoreleasePoolCount) == 0x18);
    testAutoreleaseBalancesRetainAndRelease();
    testNestedPoolDrainsOnlyCurrentPool();
    testRemoveObjectErasesOnlyCurrentPoolEntriesAndBalancesCounter();
    return 0;
}
