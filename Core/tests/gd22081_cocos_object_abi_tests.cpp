#include "Gd22081CocosObjectAbi.h"

#include <cassert>
#include <cstddef>
#include <cstdint>

namespace {

using falkana::gd22081::cocos_abi::CCObjectPrefix;
using falkana::gd22081::cocos_abi::isSingleReference;
using falkana::gd22081::cocos_abi::release;
using falkana::gd22081::cocos_abi::retain;
using falkana::gd22081::cocos_abi::retainCount;

struct TestObject {
    CCObjectPrefix base{};
    std::uint32_t deletingDestructorCalls = 0;
};

void fakeDeletingDestructor(void* raw) {
    auto* object = static_cast<TestObject*>(raw);
    ++object->deletingDestructorCalls;
}

void testReferenceCountAndDeletingDestructorDispatch() {
    using Destructor = falkana::gd22081::cocos_abi::CCObjectDeletingDestructor;
    Destructor vtable[3] = {nullptr, nullptr, &fakeDeletingDestructor};

    TestObject object{};
    object.base.vtableAddressPoint =
        reinterpret_cast<std::uintptr_t>(vtable);
    object.base.referenceCount = 1;

    assert(retainCount(&object.base) == 1);
    assert(isSingleReference(&object.base));

    retain(&object.base);
    assert(retainCount(&object.base) == 2);
    assert(!isSingleReference(&object.base));

    release(&object.base);
    assert(retainCount(&object.base) == 1);
    assert(object.deletingDestructorCalls == 0);

    release(&object.base);
    assert(retainCount(&object.base) == 0);
    assert(object.deletingDestructorCalls == 1);
}

} // namespace

int main() {
    static_assert(offsetof(CCObjectPrefix, referenceCount) == 0x14);
    static_assert(sizeof(CCObjectPrefix) == 0x38);
    testReferenceCountAndDeletingDestructorDispatch();
    return 0;
}
