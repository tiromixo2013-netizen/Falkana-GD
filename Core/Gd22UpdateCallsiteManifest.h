#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::audit {

struct UpdateCallsiteRecord {
    std::uint32_t callerInstruction;
    const char* callee;
};

// Direct BL callsites observed inside the exact ELF range for
// GJBaseGameLayer::update(float), 0x0089d808..0x0089e918.
// Addresses are caller instruction addresses, not callee entry points.
// Conditional/repeated execution remains governed by the original branches.
inline constexpr std::array<UpdateCallsiteRecord, 26> gd22081UpdateCallsites{{
    {0x0089d8b0, "GJEffectManager::updateEffects"},
    {0x0089d8bc, "PlayerObject::updateEffects (player 1)"},
    {0x0089d8c8, "PlayerObject::updateEffects (player 2)"},
    {0x0089de38, "GJEffectManager::updateSpawnTriggers"},
    {0x0089de6c, "GJBaseGameLayer::processCommands"},
    {0x0089dff8, "GJEffectManager::prepareMoveActions"},
    {0x0089e008, "GJBaseGameLayer::processMoveActionsStep"},
    {0x0089e010, "GJEffectManager::postMoveActions"},
    {0x0089e060, "PlayerObject::updateInternalActions"},
    {0x0089e0a8, "GJBaseGameLayer::checkCollisions (pass 1)"},
    {0x0089e0c0, "PlayerObject::updateSpecial (pass 1)"},
    {0x0089e124, "PlayerObject::updateRotation (pass 1)"},
    {0x0089e16c, "GJBaseGameLayer::updateSavePositionObjects"},
    {0x0089e1a4, "GJGameState::updateTweenActions"},
    {0x0089e1b0, "GJBaseGameLayer::updateCamera"},
    {0x0089e220, "GJBaseGameLayer::updateCollisionBlocks"},
    {0x0089e230, "GJEffectManager::postCollisionCheck"},
    {0x0089e238, "GJBaseGameLayer::checkRepellPlayer"},
    {0x0089e240, "GJBaseGameLayer::processStateObjects"},
    {0x0089e248, "GJGameState::processStateTriggers"},
    {0x0089e254, "PlayerObject::updateCheckpointTest"},
    {0x0089e34c, "GJBaseGameLayer::updateTimeMod"},
    {0x0089e35c, "PlayerObject::updateInternalActions (later pass)"},
    {0x0089e374, "GJEffectManager::updateTimers"},
    {0x0089e384, "PlayerObject::updateRotation (later pass)"},
    {0x0089e390, "GJBaseGameLayer::checkSpawnObjects"}
}};

inline constexpr std::array<UpdateCallsiteRecord, 3> gd22081UpdateTailCallsites{{
    {0x0089e40c, "GJBaseGameLayer::checkCollisions (later pass)"},
    {0x0089e424, "PlayerObject::updateSpecial (later pass)"},
    {0x0089e42c, "PlayerObject::updateRotation (tail pass)"}
}};

template <std::size_t N>
constexpr bool updateCallsitesAscending(
    const std::array<UpdateCallsiteRecord, N>& records) noexcept {
    for (std::size_t i = 1; i < N; ++i) {
        if (records[i - 1].callerInstruction >= records[i].callerInstruction)
            return false;
    }
    return true;
}

static_assert(updateCallsitesAscending(gd22081UpdateCallsites));
static_assert(updateCallsitesAscending(gd22081UpdateTailCallsites));

} // namespace falkana::audit
