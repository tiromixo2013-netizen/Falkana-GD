#include "Gd22081CocosObjectAbi.h"
#include <cassert>
#include <cstddef>
#include <cstdint>
using namespace falkana::gd22081::cocos_abi;
namespace {
struct TestObject { CCObjectPrefix base{}; std::uint32_t deletingDestructorCalls = 0; };
void fakeDeletingDestructor(void* raw) { ++static_cast<TestObject*>(raw)->deletingDestructorCalls; }
void testReferenceCountAndDestructorDispatch() {
    CCObjectDeletingDestructor vtable[3] = {nullptr, nullptr, &fakeDeletingDestructor};
    TestObject object{};
    object.base.vtableAddressPoint = reinterpret_cast<std::uintptr_t>(vtable);
    object.base.referenceCount = 1;
    assert(retainCount(&object.base) == 1 && isSingleReference(&object.base));
    retain(&object.base);
    assert(retainCount(&object.base) == 2 && !isSingleReference(&object.base));
    release(&object.base);
    assert(retainCount(&object.base) == 1 && object.deletingDestructorCalls == 0);
    release(&object.base);
    assert(retainCount(&object.base) == 0 && object.deletingDestructorCalls == 1);
}
}
int main() {
    static_assert(offsetof(CCObjectPrefix, referenceCount) == 0x14);
    static_assert(sizeof(CCObjectPrefix) == 0x38);
    testReferenceCountAndDestructorDispatch();
}
