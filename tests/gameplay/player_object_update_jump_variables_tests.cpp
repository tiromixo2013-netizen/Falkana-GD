#include "falkana/recovered/player_object_update_jump_variables.hpp"

#include <array>
#include <cassert>
#include <cstddef>

int main() {
    std::array<std::byte, 0x970> player{};
    player.fill(std::byte{0x7F});
    player[0x95D] = std::byte{0x12};
    player[0x95E] = std::byte{0x34};

    falkana::recovered::updateJumpVariables(player.data());

    assert(player[0x961] == std::byte{0x12});
    assert(player[0x962] == std::byte{0x34});
    for (std::size_t offset = 0x963; offset <= 0x966; ++offset) {
        assert(player[offset] == std::byte{0});
    }
    // Neighboring bytes are intentionally untouched.
    assert(player[0x960] == std::byte{0x7F});
    assert(player[0x967] == std::byte{0x7F});
    assert(player[0x95D] == std::byte{0x12});
    assert(player[0x95E] == std::byte{0x34});
    return 0;
}
