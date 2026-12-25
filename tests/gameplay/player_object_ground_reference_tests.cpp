#include "falkana/recovered/player_object_ground_reference.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

int main() {
    std::array<std::byte, 0xB20> player{};
    std::array<std::byte, 0x520> object{};
    player.fill(std::byte{0x55});
    object.fill(std::byte{0});
    object[0x505] = std::byte{1};
    object[0x506] = std::byte{0};

    falkana::recovered::updateLastGroundObject(player.data(), object.data());

    const std::byte* storedObject = nullptr;
    std::memcpy(&storedObject, player.data() + 0x5F0, sizeof(storedObject));
    assert(storedObject == object.data());

    std::int32_t groundCounter = 0;
    std::memcpy(&groundCounter, player.data() + 0xAB4, sizeof(groundCounter));
    assert(groundCounter == 2);
    // The ceiling counter was not touched by a false source flag.
    assert(player[0xAB8] == std::byte{0x55});

    object[0x505] = std::byte{0};
    object[0x506] = std::byte{1};
    falkana::recovered::updateLastGroundObject(player.data(), object.data());
    std::int32_t ceilingCounter = 0;
    std::memcpy(&ceilingCounter, player.data() + 0xAB8, sizeof(ceilingCounter));
    assert(ceilingCounter == 2);

    const auto before = player;
    falkana::recovered::updateLastGroundObject(player.data(), nullptr);
    assert(player == before);
    return 0;
}
