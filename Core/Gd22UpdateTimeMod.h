#pragma once

#include <functional>

namespace falkana::gameplay {

// Exact branch and write order of GJBaseGameLayer::updateTimeMod(float,bool,bool)
// from Geometry Dash 2.2081 Android ARM64 ELF 0x0085b220 (120 bytes).
struct Gd22TimeModLayerState {
    float storedTimeMod{0.0f};       // layer +0x4c8
    bool storedTimeModActive{false}; // layer +0x4cc
    bool secondaryPlayerActive{false}; // layer +0x412
};

using Gd22ApplyPlayerTimeMod = std::function<void(unsigned playerIndex,
                                                  float timeMod,
                                                  bool secondaryFlag)>;

inline bool gd22UpdateTimeMod(
    Gd22TimeModLayerState& state,
    float timeMod,
    bool updatePlayers,
    bool secondaryFlag,
    const Gd22ApplyPlayerTimeMod& applyPlayer) {
    if (!updatePlayers) {
        state.storedTimeMod = timeMod;
        state.storedTimeModActive = secondaryFlag;
        return true;
    }
    if (!applyPlayer)
        return false;

    state.storedTimeModActive = false;
    state.storedTimeMod = 0.0f;
    applyPlayer(0u, timeMod, secondaryFlag);
    if (state.secondaryPlayerActive)
        applyPlayer(1u, timeMod, secondaryFlag);
    return true;
}

} // namespace falkana::gameplay
