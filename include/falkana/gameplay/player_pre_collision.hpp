#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace falkana::gameplay {

// Typed projection of the state touched by PlayerObject::preCollision().
// Unknown fields remain opaque rather than receiving guessed gameplay names.
struct PlayerPreCollisionState {
    bool grounded{};              // PlayerObject +0x9E4
    bool previousGrounded{};      // +0xB08
    bool field820{};
    bool field988{};
    bool field989{};
    bool field659{};
    bool fieldB29{};
    bool fieldB2A{};
    std::int32_t fieldB0C{};
    double fieldA70{};
    double fieldB10{};
    std::array<double, 4> contactCoordinates{}; // +0x930,+0x938,+0x940,+0x948

    std::uintptr_t rememberedObject{};          // +0x660
    std::uintptr_t secondaryRememberedObject{}; // +0x668
    std::uintptr_t collisionPointerArray{};      // +0x6C8
    std::size_t collisionPointerCount{};         // +0x6D0
    std::uintptr_t transientNodeHead{};           // +0x6D8
    std::uintptr_t transientNodeTailOrState{};    // +0x6E0
};

struct PlayerPreCollisionCallbacks {
    // Frees the linked nodes rooted at +0x6D8, in their original next-pointer order.
    std::function<void(std::uintptr_t head)> releaseTransientNodes;
    // Clears collisionPointerCount * sizeof(void*) bytes at the +0x6C8 array.
    std::function<void(std::uintptr_t array, std::size_t count)> clearCollisionPointerArray;
    // Reads GameObject +0x384 (the collision dictionary key), not +0x3E6.
    std::function<std::int32_t(std::uintptr_t gameObject)> readCollisionKey;
    // Re-inserts remembered objects into the freshly cleared collision map.
    std::function<void(std::int32_t key, std::uintptr_t gameObject)> insertRememberedObject;
};

class PlayerPreCollision {
public:
    // Mirrors the verified write and callback order of PlayerObject::preCollision().
    static void run(PlayerPreCollisionState& state,
                    const PlayerPreCollisionCallbacks& callbacks = {});
};

} // namespace falkana::gameplay
