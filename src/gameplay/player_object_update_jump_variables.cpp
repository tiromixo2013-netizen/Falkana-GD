#include "falkana/recovered/player_object_update_jump_variables.hpp"

namespace falkana::recovered {
namespace {
constexpr std::size_t kPreviousJumpState = 0x95D;
constexpr std::size_t kPreviousHoldState = 0x95E;
constexpr std::size_t kJumpState = 0x961;
constexpr std::size_t kHoldState = 0x962;
constexpr std::size_t kResetBegin = 0x963;
constexpr std::size_t kResetEnd = 0x966;
} // namespace

void updateJumpVariables(std::byte* playerObject) noexcept {
    // Mirrors the six byte assignments in the recovered function:
    // [0x961]=[0x95D], [0x962]=[0x95E], [0x963..0x966]=0.
    playerObject[kJumpState] = playerObject[kPreviousJumpState];
    playerObject[kHoldState] = playerObject[kPreviousHoldState];
    for (std::size_t offset = kResetBegin; offset <= kResetEnd; ++offset) {
        playerObject[offset] = std::byte{0};
    }
}

} // namespace falkana::recovered
