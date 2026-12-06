#include "Gd22081CCArrayAbi.h"

#include <cassert>
#include <cstddef>
#include <cstdint>

using namespace falkana::gd22081::cocos_abi;

int main() {
    static_assert(sizeof(void*) == 8);
    static_assert(sizeof(CCObjectPrefix) == 0x38);
    static_assert(sizeof(CCArrayAbi) == 0x40);
    static_assert(offsetof(CCArrayAbi, arrayStorage) == 0x38);
    static_assert(sizeof(CCArrayStorageAbi) == 0x18);
    static_assert(offsetof(CCArrayStorageAbi, childIndex) == 0x08);
    static_assert(offsetof(CCArrayStorageAbi, reserved0c) == 0x0c);
    static_assert(offsetof(CCArrayStorageAbi, objects) == 0x10);

    CCArrayStorageAbi storage{};
    storage.count = 3;
    storage.capacity = 8;
    storage.childIndex = -1;
    storage.reserved0c = 0;
    assert(storage.count == 3);
    assert(storage.capacity == 8);
    assert(storage.childIndex == -1);
    assert(storage.reserved0c == 0);
    return 0;
}
