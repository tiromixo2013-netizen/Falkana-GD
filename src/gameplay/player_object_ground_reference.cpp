#include "falkana/recovered/player_object_ground_reference.hpp"

#include <cstdint>
#include <cstring>

namespace falkana::recovered {
namespace {
constexpr std::size_t kGameObjectHasGroundFlag = 0x505;
constexpr std::size_t kGameObjectHasCeilingFlag = 0x506;
constexpr std::size_t kLastGroundObject = 0x5F0;
constexpr std::size_t kGroundCounter = 0xAB4;
constexpr std::size_t kCeilingCounter = 0xAB8;
constexpr std::int32_t kContactCounterValue = 2;
static_assert(sizeof(void*) == 8, "This recovered layout is Android64-only");
} // namespace

void updateLastGroundObject(std::byte* playerObject,
                            const std::byte* gameObject) noexcept {
    if (gameObject == nullptr) {
        return;
    }

    std::memcpy(playerObject + kLastGroundObject, &gameObject, sizeof(gameObject));

    if (gameObject[kGameObjectHasGroundFlag] != std::byte{0}) {
        std::memcpy(playerObject + kGroundCounter, &kContactCounterValue,
                    sizeof(kContactCounterValue));
    }
    if (gameObject[kGameObjectHasCeilingFlag] != std::byte{0}) {
        std::memcpy(playerObject + kCeilingCounter, &kContactCounterValue,
                    sizeof(kContactCounterValue));
    }
}

} // namespace falkana::recovered
