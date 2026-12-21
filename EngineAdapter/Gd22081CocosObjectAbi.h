#pragma once
#include <cstddef>
#include <cstdint>

namespace falkana::gd22081::cocos_abi {
struct alignas(8) CCObjectPrefix {
    std::uintptr_t vtableAddressPoint;
    std::byte unknown08To13[0x0c];
    std::uint32_t referenceCount;
    std::uint32_t autoreleasePoolCount;
    std::byte unknown1cTo37[0x1c];
};
static_assert(offsetof(CCObjectPrefix, vtableAddressPoint) == 0x00);
static_assert(offsetof(CCObjectPrefix, referenceCount) == 0x14);
static_assert(offsetof(CCObjectPrefix, autoreleasePoolCount) == 0x18);
static_assert(sizeof(CCObjectPrefix) == 0x38);
inline constexpr std::size_t kCCObjectReferenceCountOffset = 0x14;
inline constexpr std::size_t kCCObjectDeletingDestructorSlot = 2;
using CCObjectDeletingDestructor = void (*)(void*);
inline void retain(CCObjectPrefix* object) noexcept { if (object) ++object->referenceCount; }
inline void release(CCObjectPrefix* object) noexcept {
    if (!object) return;
    --object->referenceCount;
    if (object->referenceCount == 0) {
        auto* slots = reinterpret_cast<CCObjectDeletingDestructor*>(object->vtableAddressPoint);
        slots[kCCObjectDeletingDestructorSlot](object);
    }
}
inline std::uint32_t retainCount(const CCObjectPrefix* object) noexcept {
    return object ? object->referenceCount : 0;
}
inline bool isSingleReference(const CCObjectPrefix* object) noexcept {
    return object && object->referenceCount == 1;
}
} // namespace falkana::gd22081::cocos_abi
