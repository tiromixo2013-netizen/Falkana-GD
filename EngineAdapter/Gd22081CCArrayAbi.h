#pragma once
#include "Gd22081CocosObjectAbi.h"
#include <cstddef>
#include <cstdint>
#include <type_traits>
namespace falkana::gd22081::cocos_abi {
struct alignas(8) CCArrayAbi { CCObjectPrefix object; std::uintptr_t arrayStorage; };
struct alignas(8) CCArrayStorageAbi {
    std::uint32_t count;
    std::uint32_t capacity;
    std::int32_t childIndex;
    std::uint32_t reserved0c;
    std::uintptr_t objects;
};
static_assert(std::is_standard_layout_v<CCArrayAbi>);
static_assert(offsetof(CCArrayAbi, arrayStorage) == 0x38 && sizeof(CCArrayAbi) == 0x40);
static_assert(alignof(CCArrayAbi) == 8);
static_assert(std::is_standard_layout_v<CCArrayStorageAbi>);
static_assert(offsetof(CCArrayStorageAbi, count) == 0x00);
static_assert(offsetof(CCArrayStorageAbi, capacity) == 0x04);
static_assert(offsetof(CCArrayStorageAbi, childIndex) == 0x08);
static_assert(offsetof(CCArrayStorageAbi, objects) == 0x10);
static_assert(sizeof(CCArrayStorageAbi) == 0x18 && alignof(CCArrayStorageAbi) == 8);
inline constexpr std::size_t kCCArrayStorageOffset = 0x38;
inline constexpr std::size_t kCCArrayObjectSize = 0x40;
inline constexpr std::size_t kCCArrayStorageSize = 0x18;
inline constexpr std::size_t kCCArrayStorageObjectsOffset = 0x10;
} // namespace falkana::gd22081::cocos_abi
