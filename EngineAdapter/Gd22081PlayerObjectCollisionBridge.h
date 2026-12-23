#pragma once

#include "Gd22081PlayerObjectStateMutator.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace falkana::gd22081::abi {

// Read-only view of the two GameObject bytes consumed by
// PlayerObject::updateLastGroundObject (ELF VA 0x6232fc).
struct OriginalGameObjectGroundFlags final {
    const std::byte* data{nullptr};
    std::size_t size{0};

    bool read(std::size_t offset, bool& value) const noexcept {
        if (!data || offset >= size)
            return false;
        std::uint8_t byte = 0;
        std::memcpy(&byte, data + offset, sizeof(byte));
        value = byte != 0;
        return true;
    }
};

class PlayerObjectCollisionBridge final {
public:
    // Mirrors the verified state effects of updateLastGroundObject:
    // null object => no-op; otherwise save identity at +0x5f0;
    // GameObject +0x505 sets +0xab4 to 2, else +0x506 sets +0xab8 to 2.
    // This is the state half only: the caller still owns object iteration,
    // collision geometry, and the original collision response dispatch.
    static bool updateLastGroundObject(
        const MutableOriginalObjectBytes& player,
        const void* originalGameObject,
        const OriginalGameObjectGroundFlags& flags) noexcept {
        if (!originalGameObject)
            return true;

        if (!player.contains(PlayerObjectField::LastGroundObject, sizeof(originalGameObject)) ||
            !player.contains(PlayerObjectField::GroundCollisionTimer, sizeof(std::int32_t)) ||
            !player.contains(PlayerObjectField::CeilingCollisionTimer, sizeof(std::int32_t)))
            return false;

        bool groundFlag = false;
        bool ceilingFlag = false;
        if (!flags.read(0x505, groundFlag) || !flags.read(0x506, ceilingFlag))
            return false;

        const auto identity = reinterpret_cast<std::uintptr_t>(originalGameObject);
        std::memcpy(player.data + offsetOf(PlayerObjectField::LastGroundObject),
                    &identity, sizeof(identity));

        constexpr std::int32_t collisionTimer = 2;
        if (groundFlag) {
            std::memcpy(player.data + offsetOf(PlayerObjectField::GroundCollisionTimer),
                        &collisionTimer, sizeof(collisionTimer));
        } else if (ceilingFlag) {
            std::memcpy(player.data + offsetOf(PlayerObjectField::CeilingCollisionTimer),
                        &collisionTimer, sizeof(collisionTimer));
        }
        return true;
    }
};

} // namespace falkana::gd22081::abi
