#pragma once

#include <cstddef>
#include <cstdint>

namespace falkana::gd22081::cocos_abi {

// Verified from Geometry Dash 2.2081 Android ARM64 libcocos2dcpp.so.
// This is only the known CCObject prefix; unknown fields remain opaque.
struct alignas(8) CCObjectPrefix {
    std::uintptr_t vtableAddressPoint;       // +0x00
    std::byte unknown08To13[0x0c];            // +0x08
    std::uint32_t referenceCount;             // +0x14
    std::uint32_t autoreleasePoolCount;        // +0x18, verified by destructor/pool code
    std::byte unknown1cTo37[0x1c];             // +0x1c
};

static_assert(offsetof(CCObjectPrefix, vtableAddressPoint) == 0x00);
static_assert(offsetof(CCObjectPrefix, referenceCount) == 0x14);
static_assert(offsetof(CCObjectPrefix, autoreleasePoolCount) == 0x18);
static_assert(sizeof(CCObjectPrefix) == 0x38);

inline constexpr std::size_t kCCObjectReferenceCountOffset = 0x14;
inline constexpr std::size_t kCCObjectDeletingDestructorSlot = 2;

// The object's vptr is the Itanium-ABI vtable address point, not the start of
// the _ZTV symbol. release() loads [vptr + 0x10], i.e. function slot 2.
using CCObjectDeletingDestructor = void (*)(void*);

inline void retain(CCObjectPrefix* object) noexcept {
    ++object->referenceCount;
}

inline void release(CCObjectPrefix* object) noexcept {
    --object->referenceCount;
    if (object->referenceCount == 0) {
        auto* slots = reinterpret_cast<CCObjectDeletingDestructor*>(
            object->vtableAddressPoint);
        slots[kCCObjectDeletingDestructorSlot](object);
    }
}

inline std::uint32_t retainCount(const CCObjectPrefix* object) noexcept {
    return object->referenceCount;
}

inline bool isSingleReference(const CCObjectPrefix* object) noexcept {
    return object->referenceCount == 1;
}

// autorelease() is intentionally not reimplemented here: it enters
// CCPoolManager::sharedPoolManager()->addObject(), whose pool lifetime and
// ownership contract must be mapped before Falkana can replace that path.

} // namespace falkana::gd22081::cocos_abi
