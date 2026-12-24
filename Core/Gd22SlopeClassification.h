#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Exact pure predicates recovered from GD 2.2081 GameObject methods.
// The native methods read a uint32_t discriminator at GameObject + 0x42c.
// Keep the numeric discriminator opaque until its complete enum is recovered.
class Gd22SlopeClassification final {
public:
    // GameObject::slopeWallLeft(), native ELF VA 0x006479b0.
    static constexpr bool wallLeft(std::uint32_t slopeKind) noexcept {
        return (slopeKind >= 2u && slopeKind <= 4u) || slopeKind == 6u;
    }

    // GameObject::slopeFloorTop(), native ELF VA 0x006479d0.
    static constexpr bool floorTop(std::uint32_t slopeKind) noexcept {
        return slopeKind == 1u || slopeKind == 3u ||
               slopeKind == 5u || slopeKind == 6u;
    }
};

} // namespace falkana::gameplay
