#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace falkana::core {

// Direct BL call sites recovered from the exact ELF-bounded
// GJBaseGameLayer::update(float) disassembly in Geometry Dash 2.2081 ARM64.
// These are evidence anchors, not executable pointers or a substitute for
// implementing the original receiver/state semantics.
struct Gd22NativeUpdateCallsite {
    std::uint32_t callerPc;
    std::uint32_t calleeElfVa;
    std::string_view callee;
};

inline constexpr std::array<Gd22NativeUpdateCallsite, 30>
    gd22NativeUpdateCallsites{{
        {0x0089de38, 0x008a4d7c, "GJEffectManager::updateSpawnTriggers(float)"},
        {0x0089de6c, 0x0088caa0, "GJBaseGameLayer::processCommands(float,bool,bool)"},
        {0x0089de78, 0x00623dc4, "PlayerObject::resetTouchedRings(bool)"},
        {0x0089de8c, 0x00622ef8, "PlayerObject::resetCollisionLog(bool)"},
        {0x0089de9c, 0x008a44d4, "GJEffectManager::preCollisionCheck()"},
        {0x0089dff8, 0x008b4f00, "GJEffectManager::prepareMoveActions(float,bool)"},
        {0x0089e008, 0x0089d1b4, "GJBaseGameLayer::processMoveActionsStep(float,bool)"},
        {0x0089e010, 0x008af240, "GJEffectManager::postMoveActions()"},
        {0x0089e060, 0x00631f4c, "PlayerObject::updateInternalActions(float)"},
        {0x0089e0a8, 0x00894970, "GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)"},
        {0x0089e0c0, 0x00622b40, "PlayerObject::updateSpecial(float)"},
        {0x0089e124, 0x00625c20, "PlayerObject::updateRotation(float)"},
        {0x0089e16c, 0x00877c58, "GJBaseGameLayer::updateSavePositionObjects()"},
        {0x0089e1a4, 0x0088086c, "GJGameState::updateTweenActions(float)"},
        {0x0089e1b0, 0x0087d8a8, "GJBaseGameLayer::updateCamera(float)"},
        {0x0089e220, 0x00860e4c, "GJBaseGameLayer::updateCollisionBlocks()"},
        {0x0089e230, 0x008b71cc, "GJEffectManager::postCollisionCheck()"},
        {0x0089e238, 0x00866264, "GJBaseGameLayer::checkRepellPlayer()"},
        {0x0089e240, 0x0085b0d8, "GJBaseGameLayer::processStateObjects()"},
        {0x0089e248, 0x0085699c, "GJGameState::processStateTriggers()"},
        {0x0089e254, 0x0062e478, "PlayerObject::updateCheckpointTest()"},
        {0x0089e328, 0x00622ef8, "PlayerObject::resetCollisionLog(bool)"},
        {0x0089e338, 0x00623dc4, "PlayerObject::resetTouchedRings(bool)"},
        {0x0089e34c, 0x0085b220, "GJBaseGameLayer::updateTimeMod(float,bool,bool)"},
        {0x0089e35c, 0x00631f4c, "PlayerObject::updateInternalActions(float)"},
        {0x0089e374, 0x008abc40, "GJEffectManager::updateTimers(float,float)"},
        {0x0089e384, 0x00625c20, "PlayerObject::updateRotation(float)"},
        {0x0089e390, 0x00884b14, "GJBaseGameLayer::checkSpawnObjects()"},
        {0x0089e40c, 0x00894970, "GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)"},
        {0x0089e424, 0x00622b40, "PlayerObject::updateSpecial(float)"},
    }};

constexpr bool gd22NativeUpdateCallsitesAreOrdered() noexcept {
    for (std::size_t i = 1; i < gd22NativeUpdateCallsites.size(); ++i) {
        if (gd22NativeUpdateCallsites[i - 1].callerPc >=
            gd22NativeUpdateCallsites[i].callerPc)
            return false;
    }
    return true;
}

} // namespace falkana::core
