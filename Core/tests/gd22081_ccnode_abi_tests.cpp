#include "Gd22081CCNodeAbi.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <type_traits>

using namespace falkana::gd22081::cocos_abi;

int main() {
    static_assert(sizeof(void*) == 8);
    static_assert(sizeof(CCNodeAbi) == 0x140);
    static_assert(offsetof(CCNodeAbi, opaque038To13f) == 0x38);
    static_assert(kCCNodeCtorFinalByteOffset < sizeof(CCNodeAbi));
    static_assert(kCCNodeChildrenArrayOffset == 0xd0);
    static_assert(kCCNodeParentOffset == 0xd8);
    static_assert(kCCNodeComponentContainerOffset == 0x130);
    static_assert(kCCNodeChildIndexingEnabledFlagOffset < sizeof(CCNodeAbi));
    static_assert(kCCNodeRunningFlagOffset < sizeof(CCNodeAbi));
    static_assert(kCCNodeCtorComponentContainerOffset + sizeof(std::uintptr_t)
                  <= sizeof(CCNodeAbi));
    static_assert(kCCNodeVTableAddressPoint - kCCNodeVTableSymbolAddress == 0x10);
    static_assert(kCCNodeVTableEntryCountIncludingHeader * sizeof(std::uintptr_t) ==
                  kCCNodeVTableSymbolSize);
    static_assert(kCCNodeVTableSlotCount + 2 ==
                  kCCNodeVTableEntryCountIncludingHeader);
    CCNodeAbi node{};
    assert(reinterpret_cast<std::uintptr_t>(&node) % alignof(CCNodeAbi) == 0);
    return 0;
}
