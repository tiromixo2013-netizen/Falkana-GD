#include "Gd22NativeUpdateCallsiteManifest.h"

#include <cassert>
#include <string_view>

int main() {
    using namespace falkana::core;

    static_assert(gd22NativeUpdateCallsites.size() == 30);
    static_assert(gd22NativeUpdateCallsitesAreOrdered());

    const auto has = [](std::uint32_t pc, std::uint32_t target,
                        std::string_view name) {
        for (const auto& entry : gd22NativeUpdateCallsites) {
            if (entry.callerPc == pc)
                return entry.calleeElfVa == target && entry.callee == name;
        }
        return false;
    };

    assert(has(0x0089de38, 0x008a4d7c,
               "GJEffectManager::updateSpawnTriggers(float)"));
    assert(has(0x0089de9c, 0x008a44d4,
               "GJEffectManager::preCollisionCheck()"));
    assert(has(0x0089e0a8, 0x00894970,
               "GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)"));
    assert(has(0x0089e220, 0x00860e4c,
               "GJBaseGameLayer::updateCollisionBlocks()"));
    assert(has(0x0089e34c, 0x0085b220,
               "GJBaseGameLayer::updateTimeMod(float,bool,bool)"));
    assert(has(0x0089e40c, 0x00894970,
               "GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)"));

    return 0;
}
