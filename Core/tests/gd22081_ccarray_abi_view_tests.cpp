#include "Gd22081CCArrayAbiView.h"

#include <cassert>
#include <cstdint>

using namespace falkana::gd22081::cocos_abi;

namespace {
struct TestObject {
    CCObjectPrefix abi{};
};

void deletingDestructor(void*) {}
using Destructor = void (*)(void*);
Destructor vtable[3] = {nullptr, nullptr, deletingDestructor};

void init(TestObject& object) {
    object.abi.vtableAddressPoint = reinterpret_cast<std::uintptr_t>(vtable);
    object.abi.referenceCount = 1;
}
}

int main() {
    TestObject a, b;
    init(a);
    init(b);

    auto* backing = ccarray::create(2);
    assert(backing);

    CCArrayAbi originalLayout{};
    originalLayout.arrayStorage = reinterpret_cast<std::uintptr_t>(backing);
    CCArrayAbiView view(&originalLayout);

    assert(view.valid());
    assert(view.count() == 0);
    assert(view.capacity() == 2);
    assert(view.addObject(&a.abi));
    assert(view.insertObject(&b.abi, 0));
    assert(view.count() == 2);
    assert(view.objectAtIndex(0) == &b.abi);
    assert(view.objectAtIndex(1) == &a.abi);
    assert(view.indexOfObject(&a.abi) == 1);
    assert(view.containsObject(&b.abi));

    assert(view.removeObjectAtIndex(0, true));
    assert(view.count() == 1);
    assert(b.abi.referenceCount == 1);
    view.removeAllObjects();
    assert(view.count() == 0);
    assert(a.abi.referenceCount == 1);

    auto* owned = backing;
    ccarray::destroy(owned);
    assert(owned == nullptr);
    originalLayout.arrayStorage = 0;
    assert(!view.valid());
    return 0;
}
