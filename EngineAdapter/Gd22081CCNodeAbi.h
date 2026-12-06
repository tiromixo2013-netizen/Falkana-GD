#pragma once

#include "Gd22081CocosObjectAbi.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace falkana::gd22081::cocos_abi {

// Opaque binary-compatible allocation envelope for cocos2d::CCNode on the
// Geometry Dash 2.2081 ARM64 build. The constructor's largest field access is
// +0x139 and CCNode::create requests exactly 0x140 bytes from operator new.
// Keep un-recovered fields opaque; this is not yet a constructible replacement.
struct alignas(8) CCNodeAbi {
    CCObjectPrefix object;              // +0x000 .. +0x037
    std::byte opaque038To13f[0x108];    // +0x038 .. +0x13f
};

static_assert(std::is_standard_layout_v<CCNodeAbi>);
static_assert(offsetof(CCNodeAbi, object) == 0x00);
static_assert(offsetof(CCNodeAbi, opaque038To13f) == 0x38);
static_assert(sizeof(CCNodeAbi) == 0x140);
static_assert(alignof(CCNodeAbi) == 8);

inline constexpr std::size_t kCCNodeObjectSize = 0x140;
inline constexpr std::size_t kCCNodeOpaqueTailOffset = 0x38;
inline constexpr std::size_t kCCNodeOpaqueTailSize = 0x108;

// Constructor-observed offsets. These constants intentionally describe
// locations only; names/semantics are withheld until all accesses are audited.
inline constexpr std::size_t kCCNodeCtorFloatBlockOffset = 0x38;
inline constexpr std::size_t kCCNodeCtorAffineTransformOffset = 0x74;
inline constexpr std::size_t kCCNodeCtorPointerBlockOffset = 0xc0;
inline constexpr std::size_t kCCNodeCtorComponentContainerOffset = 0x130;
inline constexpr std::size_t kCCNodeCtorFinalByteOffset = 0x139;

// Directly observed child-tree offsets from CCNode::addChild/insertChild/
// detachChild/visit/destructor disassembly. These are offsets, not a complete
// semantic field declaration.
inline constexpr std::size_t kCCNodeChildrenArrayOffset = 0xd0;
inline constexpr std::size_t kCCNodeParentOffset = 0xd8;
inline constexpr std::size_t kCCNodeComponentContainerOffset = 0x130;
inline constexpr std::size_t kCCNodeGridOffset = 0xc8;
inline constexpr std::size_t kCCNodeChildIndexOffset = 0x24;
inline constexpr std::size_t kCCNodeChildZOrderOffset = 0x2c;
inline constexpr std::size_t kCCNodeChildTagOffset = 0x10;
inline constexpr std::size_t kCCNodeChildRunningStateOffset = 0x34;
inline constexpr std::size_t kCCNodeRunningFlagOffset = 0x110;
inline constexpr std::size_t kCCNodeReorderChildrenFlagOffset = 0x120;
inline constexpr std::size_t kCCNodeChildIndexingEnabledFlagOffset = 0x138;

// ELF _ZTV symbol begins at 0x01200120. Under the Itanium ABI the vtable
// address point is two pointer-width entries after the symbol start.
inline constexpr std::uintptr_t kCCNodeVTableSymbolAddress = 0x01200120;
inline constexpr std::uintptr_t kCCNodeVTableAddressPoint = 0x01200130;
inline constexpr std::size_t kCCNodeVTableSymbolSize = 896;
inline constexpr std::size_t kCCNodeVTableEntryCountIncludingHeader = 112;
inline constexpr std::size_t kCCNodeVTableSlotCount = 110; // 112 total words minus 2 Itanium header words

} // namespace falkana::gd22081::cocos_abi
