#pragma once
#include "Gd22081CocosObjectAbi.h"
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace falkana::gd22081::cocos_abi {
struct alignas(8) CCNodeAbi {
    CCObjectPrefix object;
    std::byte opaque038To13f[0x108];
};
static_assert(std::is_standard_layout_v<CCNodeAbi>);
static_assert(offsetof(CCNodeAbi, object) == 0x00);
static_assert(offsetof(CCNodeAbi, opaque038To13f) == 0x38);
static_assert(sizeof(CCNodeAbi) == 0x140);
static_assert(alignof(CCNodeAbi) == 8);
inline constexpr std::size_t kCCNodeObjectSize = 0x140;
inline constexpr std::size_t kCCNodeChildrenArrayOffset = 0xd0;
inline constexpr std::size_t kCCNodeParentOffset = 0xd8;
inline constexpr std::size_t kCCNodeComponentContainerOffset = 0x130;
inline constexpr std::size_t kCCNodeChildIndexOffset = 0x24;
inline constexpr std::size_t kCCNodeChildZOrderOffset = 0x2c;
inline constexpr std::size_t kCCNodeRunningFlagOffset = 0x110;
inline constexpr std::size_t kCCNodeReorderChildrenFlagOffset = 0x120;
inline constexpr std::size_t kCCNodeChildIndexingEnabledFlagOffset = 0x138;
inline constexpr std::uintptr_t kCCNodeVTableSymbolAddress = 0x01200120;
inline constexpr std::uintptr_t kCCNodeVTableAddressPoint = 0x01200130;
inline constexpr std::size_t kCCNodeVTableSymbolSize = 896;
inline constexpr std::size_t kCCNodeVTableEntryCountIncludingHeader = 112;
inline constexpr std::size_t kCCNodeVTableSlotCount = 110;
} // namespace falkana::gd22081::cocos_abi
