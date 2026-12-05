#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::audit {

struct Gd22FlipGravityCallsite {
    std::uint32_t pc;
    const char* callee;
};

struct Gd22FlipGravityMemoryAccess {
    std::uint32_t pc;
    std::uint16_t offset;
    bool write;
    const char* instruction;
};

// Exact ARM64 ELF range: PlayerObject::flipGravity(bool,bool), 0x0062e7d8..0x0062e9e0.
inline constexpr std::uint32_t gd22FlipGravityStart = 0x0062e7d8;
inline constexpr std::uint32_t gd22FlipGravitySize = 520;

inline constexpr std::array<Gd22FlipGravityCallsite, 14> gd22FlipGravityCallsites{{
    {0x0062e800, "PlayerObject::placeStreakPoint"},
    {0x0062e820, "PlayerObject::gameEventTriggered"},
    {0x0062e858, "PlayerObject::resetCollisionLog"},
    {0x0062e87c, "PlayerObject::updatePlayerScale"},
    {0x0062e884, "PlayerObject::updatePlayerArt"},
    {0x0062e898, "cocos2d::CCPoint::operator="},
    {0x0062e8d4, "PlayerObject::gameEventTriggered"},
    {0x0062e934, "PlayerObject::spawnPortalCircle"},
    {0x0062e93c, "GameManager::sharedState"},
    {0x0062e948, "GameManager::sharedState"},
    {0x0062e978, "PlayerObject::activateStreak"},
    {0x0062e984, "cocos2d::CCPoint::operator="},
    {0x0062e9a0, "PlayerObject::stopRotation"},
    {0x0062e9d8, "PlayerObject::spawnPortalCircle"}
}};

// Explicit [x19,#offset] operations while x19 still aliases incoming this.
// Raw offsets only; this manifest intentionally assigns no semantic field names.
inline constexpr std::array<Gd22FlipGravityMemoryAccess, 17> gd22FlipGravityMemory{{
    {0x0062e804, 0x0997, true,  "strb w20, [x19, #2455]"},
    {0x0062e808, 0x0c18, false, "ldr x0, [x19, #3096]"},
    {0x0062e824, 0x0a70, false, "ldr x1, [x19, #2672]"},
    {0x0062e828, 0x0989, false, "ldrb w0, [x19, #2441]"},
    {0x0062e830, 0x0a01, true,  "strb wzr, [x19, #2561]"},
    {0x0062e834, 0x07e0, true,  "str x1, [x19, #2016]"},
    {0x0062e838, 0x0938, true,  "str d0, [x19, #2360]"},
    {0x0062e83c, 0x0930, true,  "str d0, [x19, #2352]"},
    {0x0062e844, 0x067c, false, "ldrb w0, [x19, #1660]"},
    {0x0062e84c, 0x067c, true,  "strb w0, [x19, #1660]"},
    {0x0062e85c, 0x07c1, false, "ldrb w0, [x19, #1985]"},
    {0x0062e864, 0x0978, false, "ldr d0, [x19, #2424]"},
    {0x0062e870, 0x0978, true,  "str d0, [x19, #2424]"},
    {0x0062e888, 0x0993, false, "ldrb w0, [x19, #2451]"},
    {0x0062e89c, 0x0999, true,  "strb wzr, [x19, #2457]"},
    {0x0062e8a0, 0x0993, false, "ldrb w0, [x19, #2451]"},
    {0x0062e8a8, 0x099c, false, "ldrb w0, [x19, #2460]"}
}};

template <std::size_t N>
constexpr bool gd22FlipGravityPcAscending(
    const std::array<Gd22FlipGravityCallsite, N>& rows) noexcept {
    for (std::size_t i = 1; i < N; ++i)
        if (rows[i - 1].pc >= rows[i].pc) return false;
    return true;
}

template <std::size_t N>
constexpr bool gd22FlipGravityMemoryPcAscending(
    const std::array<Gd22FlipGravityMemoryAccess, N>& rows) noexcept {
    for (std::size_t i = 1; i < N; ++i)
        if (rows[i - 1].pc >= rows[i].pc) return false;
    return true;
}

static_assert(gd22FlipGravityPcAscending(gd22FlipGravityCallsites));
static_assert(gd22FlipGravityMemoryPcAscending(gd22FlipGravityMemory));
static_assert(gd22FlipGravityStart + gd22FlipGravitySize == 0x0062e9e0);

} // namespace falkana::audit
