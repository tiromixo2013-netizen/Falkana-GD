#include "falkana/recovered/player_object_reset_collision_values.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

int main() {
    std::array<std::byte, 0x970> player{};
    player.fill(std::byte{0xA5});

    const std::uint64_t values[4] = {
        0x3FF0000000000000ULL,
        0x4000000000000000ULL,
        0x4008000000000000ULL,
        0x4010000000000000ULL,
    };
    for (std::size_t i = 0; i < 4; ++i) {
        std::memcpy(player.data() + 0x930 + i * 8, &values[i], sizeof(values[i]));
    }

    falkana::recovered::resetCollisionValues(player.data());

    for (std::size_t i = 0; i < 4; ++i) {
        std::uint64_t actual = 1;
        std::memcpy(&actual, player.data() + 0x930 + i * 8, sizeof(actual));
        assert(actual == 0);
    }

    // The routine writes exactly four 8-byte slots.
    assert(player[0x92F] == std::byte{0xA5});
    assert(player[0x950] == std::byte{0xA5});
    return 0;
}
