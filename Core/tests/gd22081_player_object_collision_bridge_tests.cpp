#include "Gd22081PlayerObjectCollisionBridge.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

using namespace falkana::gd22081::abi;

static std::int32_t readI32(const std::array<std::byte, 0x0ac0>& bytes,
                            PlayerObjectField field) {
    std::int32_t value = 0;
    std::memcpy(&value, bytes.data() + offsetOf(field), sizeof(value));
    return value;
}

int main() {
    std::array<std::byte, 0x0ac0> player{};
    std::array<std::byte, 0x510> object{};
    object[0x505] = std::byte{1};
    object[0x506] = std::byte{1};

    const MutableOriginalObjectBytes playerView{player.data(), player.size()};
    const OriginalGameObjectGroundFlags objectView{object.data(), object.size()};
    const void* identity = reinterpret_cast<const void*>(std::uintptr_t{0x12345678});

    assert(PlayerObjectCollisionBridge::updateLastGroundObject(
        playerView, identity, objectView));

    std::uintptr_t storedIdentity = 0;
    std::memcpy(&storedIdentity,
        player.data() + offsetOf(PlayerObjectField::LastGroundObject),
        sizeof(storedIdentity));
    assert(storedIdentity == reinterpret_cast<std::uintptr_t>(identity));
    assert(readI32(player, PlayerObjectField::GroundCollisionTimer) == 2);
    assert(readI32(player, PlayerObjectField::CeilingCollisionTimer) == 0);

    // Ground flag has priority over the ceiling flag.
    object[0x505] = std::byte{0};
    object[0x506] = std::byte{1};
    assert(PlayerObjectCollisionBridge::updateLastGroundObject(
        playerView, identity, objectView));
    assert(readI32(player, PlayerObjectField::CeilingCollisionTimer) == 2);

    // Null object is an exact no-op, including with unavailable flag storage.
    const auto before = player;
    assert(PlayerObjectCollisionBridge::updateLastGroundObject(
        playerView, nullptr, OriginalGameObjectGroundFlags{}));
    assert(player == before);

    // Truncated object flags and truncated PlayerObject are rejected without writes.
    auto shortPlayer = player;
    shortPlayer.fill(std::byte{0});
    const auto shortBefore = shortPlayer;
    assert(!PlayerObjectCollisionBridge::updateLastGroundObject(
        {shortPlayer.data(), offsetOf(PlayerObjectField::CeilingCollisionTimer)},
        identity, objectView));
    assert(shortPlayer == shortBefore);
    assert(!PlayerObjectCollisionBridge::updateLastGroundObject(
        playerView, identity, {object.data(), 0x506}));
    assert(player == before);
    return 0;
}
