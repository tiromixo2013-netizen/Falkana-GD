#include "Gd22081AutoreleasePoolAdapter.h"
#include <cassert>
#include <cstddef>
#include <cstdint>
using namespace falkana::gd22081::cocos_abi;
namespace {
struct TestObject { CCObjectPrefix base{}; std::uint32_t deletingDestructorCalls{0}; };
void fakeDeletingDestructor(void* raw) { ++static_cast<TestObject*>(raw)->deletingDestructorCalls; }
void initialize(TestObject& o, CCObjectDeletingDestructor* v) {
    o.base.vtableAddressPoint = reinterpret_cast<std::uintptr_t>(v);
    o.base.referenceCount = 1; o.base.autoreleasePoolCount = 0;
}
void testAutoreleaseAndFinalize() {
    CCObjectDeletingDestructor v[3] = {nullptr,nullptr,&fakeDeletingDestructor};
    TestObject o{}; initialize(o,v);
    Gd22081AutoreleasePoolAdapter pools;
    assert(pools.autorelease(&o.base) == &o.base);
    assert(o.base.referenceCount == 1 && o.base.autoreleasePoolCount == 1);
    pools.finalize();
    assert(o.base.autoreleasePoolCount == 0 && o.base.referenceCount == 0);
    assert(o.deletingDestructorCalls == 1 && pools.poolCount() == 1);
}
void testNestedPools() {
    CCObjectDeletingDestructor v[3] = {nullptr,nullptr,&fakeDeletingDestructor};
    TestObject a{},b{}; initialize(a,v); initialize(b,v);
    Gd22081AutoreleasePoolAdapter pools;
    pools.autorelease(&a.base); pools.push(); pools.autorelease(&b.base);
    pools.pop();
    assert(pools.poolCount() == 1 && pools.currentObjectCount() == 1);
    assert(b.base.referenceCount == 0 && b.deletingDestructorCalls == 1);
    assert(a.base.referenceCount == 1 && a.deletingDestructorCalls == 0);
    pools.pop();
    assert(pools.poolCount() == 1 && a.base.referenceCount == 0 && a.deletingDestructorCalls == 1);
}
void testRemoveObject() {
    CCObjectDeletingDestructor v[3] = {nullptr,nullptr,&fakeDeletingDestructor};
    TestObject o{}; initialize(o,v);
    Gd22081AutoreleasePoolAdapter pools; pools.autorelease(&o.base);
    pools.removeObject(&o.base);
    assert(o.base.autoreleasePoolCount == 0 && pools.currentObjectCount() == 0);
    assert(o.base.referenceCount == 1 && o.deletingDestructorCalls == 0);
    release(&o.base);
    assert(o.base.referenceCount == 0 && o.deletingDestructorCalls == 1);
    pools.pop();
    assert(o.deletingDestructorCalls == 1);
}
}
int main() {
    static_assert(offsetof(CCObjectPrefix, referenceCount) == 0x14);
    static_assert(offsetof(CCObjectPrefix, autoreleasePoolCount) == 0x18);
    testAutoreleaseAndFinalize(); testNestedPools(); testRemoveObject();
}
