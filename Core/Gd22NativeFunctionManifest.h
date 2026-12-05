#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace falkana::gameplay::abi22081 {

struct NativeFunctionRange {
    std::string_view symbol;
    std::uint32_t elfVa;
    std::uint32_t sizeBytes;
};

inline constexpr std::array<NativeFunctionRange, 18> kCriticalPlayerAndCollisionFunctions{{
    {"PlayerObject::updateJump(float)", 0x00634c40, 4284},
    {"PlayerObject::updateMove(float)", 0x0062b290, 5512},
    {"PlayerObject::update(float)", 0x0063f4d8, 3324},
    {"PlayerObject::flipGravity(bool,bool)", 0x0062e7d8, 520},
    {"PlayerObject::hitGround(GameObject*,bool)", 0x0062cfd0, 1664},
    {"PlayerObject::preSlopeCollision(float,GameObject*)", 0x00633270, 1252},
    {"PlayerObject::collidedWithObjectInternal(float,GameObject*,CCRect,bool)", 0x0062ea78, 6768},
    {"GJBaseGameLayer::update(float)", 0x0089d808, 4392},
    {"GJBaseGameLayer::collisionCheckObjects(...)", 0x0088b734, 4132},
    {"GJBaseGameLayer::checkCollisions(...)", 0x00894970, 3956},
    {"GJBaseGameLayer::updateTimeMod(float,bool,bool)", 0x0085b220, 120},
    {"GJBaseGameLayer::processMoveActionsStep(float,bool)", 0x0089d1b4, 304},
    {"PlayerObject::updateInternalActions(float)", 0x00631f4c, 12},
    {"PlayerObject::updateSpecial(float)", 0x00622b40, 132},
    {"PlayerObject::gameEventTriggered(int,int)", 0x00623f78, 24},
    {"PlayerObject::stopRotation(bool)", 0x00622ecc, 24},
    {"PlayerObject::activateStreak()", 0x006295b0, 224},
    {"PlayerObject::deactivateStreak(bool)", 0x006299a0, 108}
}};

constexpr bool criticalRangesAreValid() noexcept {
    for (const auto& range : kCriticalPlayerAndCollisionFunctions) {
        if (range.symbol.empty() || range.elfVa == 0 || range.sizeBytes == 0)
            return false;
    }
    return true;
}

constexpr const NativeFunctionRange* findCriticalRange(std::uint32_t elfVa) noexcept {
    for (const auto& range : kCriticalPlayerAndCollisionFunctions)
        if (range.elfVa == elfVa) return &range;
    return nullptr;
}

static_assert(criticalRangesAreValid());
static_assert(findCriticalRange(0x00634c40)->sizeBytes == 4284);
static_assert(findCriticalRange(0x0062b290)->sizeBytes == 5512);
static_assert(findCriticalRange(0x0062ea78)->sizeBytes == 6768);
static_assert(findCriticalRange(0x00894970)->sizeBytes == 3956);

} // namespace falkana::gameplay::abi22081
