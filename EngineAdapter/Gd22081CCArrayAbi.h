#pragma once

#include "Gd22081CocosObjectAbi.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace falkana::gd22081::cocos_abi {

// Layout recovered from the uploaded Geometry Dash 2.2081 ARM64
// libcocos2dcpp.so (Build ID ca621323d54c1d94f5f13a2778ce9c8baa31b9a8).
// CCArray derives from CCObject (0x38 bytes) and stores one _ccArray*
// at +0x38. The class allocation path requests exactly 0x40 bytes.
struct alignas(8) CCArrayAbi {
    CCObjectPrefix object;       // +0x00 .. +0x37
    std::uintptr_t arrayStorage; // +0x38
};

// Native cocos2d::_ccArray backing allocation: malloc(0x18).
// Field accesses in ccArrayNew/append/remove helpers confirm these offsets.
// childIndex is initialized to -1; +0x0c remains opaque.
struct alignas(8) CCArrayStorageAbi {
    std::uint32_t count;         // +0x00
    std::uint32_t capacity;      // +0x04
    std::int32_t childIndex;     // +0x08; initialized to -1
    std::uint32_t reserved0c;    // +0x0c; untouched by inspected helpers
    std::uintptr_t objects;      // +0x10; CCObject* array, 8 bytes each
};

static_assert(std::is_standard_layout_v<CCArrayAbi>);
static_assert(offsetof(CCArrayAbi, object) == 0x00);
static_assert(offsetof(CCArrayAbi, arrayStorage) == 0x38);
static_assert(sizeof(CCArrayAbi) == 0x40);
static_assert(alignof(CCArrayAbi) == 8);

static_assert(std::is_standard_layout_v<CCArrayStorageAbi>);
static_assert(offsetof(CCArrayStorageAbi, count) == 0x00);
static_assert(offsetof(CCArrayStorageAbi, capacity) == 0x04);
static_assert(offsetof(CCArrayStorageAbi, childIndex) == 0x08);
static_assert(offsetof(CCArrayStorageAbi, objects) == 0x10);
static_assert(sizeof(CCArrayStorageAbi) == 0x18);
static_assert(alignof(CCArrayStorageAbi) == 8);

inline constexpr std::size_t kCCArrayStorageOffset = 0x38;
inline constexpr std::size_t kCCArrayObjectSize = 0x40;
inline constexpr std::size_t kCCArrayStorageSize = 0x18;
inline constexpr std::size_t kCCArrayStorageObjectsOffset = 0x10;

// ABI layout only. Do not construct these with Falkana ownership semantics
// until the native retain/release, child-index, and autorelease paths are
// implemented and tested against the original binary.
} // namespace falkana::gd22081::cocos_abi
