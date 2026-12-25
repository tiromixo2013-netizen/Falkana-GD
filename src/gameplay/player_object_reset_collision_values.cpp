#include "falkana/recovered/player_object_reset_collision_values.hpp"

#include <cstring>

namespace falkana::recovered {
namespace {
constexpr std::size_t kFirstCollisionValue = 0x930;
constexpr std::size_t kCollisionValueCount = 4;
constexpr std::size_t kCollisionValueBytes = kCollisionValueCount * sizeof(double);
} // namespace

void resetCollisionValues(std::byte* playerObject) noexcept {
    // ARM64: FMOV D0, XZR; STR D0 at +0x930, +0x938, +0x940, +0x948.
    std::memset(playerObject + kFirstCollisionValue, 0, kCollisionValueBytes);
}

} // namespace falkana::recovered
