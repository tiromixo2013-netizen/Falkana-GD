#pragma once

#include <functional>

namespace falkana::gameplay {

struct PlayerReverseState {
    bool reverse99A{};          // PlayerObject +0x99A
    bool gravityOrReverse99B{}; // PlayerObject +0x99B
    bool ballMode993{};         // PlayerObject +0x993
    bool streakEnabled994{};    // PlayerObject +0x994
    bool hasHardStreak950{};    // PlayerObject +0x950
    unsigned rotationState9A0{}; // PlayerObject +0x9A0
    bool spriteMirror1B9{};     // byte at *(+0x790) + 0x1B9
};

struct PlayerReverseCallbacks {
    std::function<void(bool)> setSpriteMirror;
    std::function<void(float)> setSpriteScaleX;
    std::function<void()> updatePlayerGlow;
    std::function<void()> updatePlayerArt;
    std::function<void()> createFadeOutDartStreak;
    std::function<void()> resetHardStreak;
    std::function<void()> placeStreakPoint;
    std::function<void(bool, int)> runRotateAction;
};

struct PlayerReverseResult {
    bool reverseFlagChanged{};
    bool fadeOutStreakCreated{};
    bool hardStreakReset{};
    bool rotationRequested{};
    float scaleX{1.0F};
};

class PlayerReverseTransition {
public:
    // Port of PlayerObject::doReversePlayer(bool), Ghidra 0x0072A2C4.
    static PlayerReverseResult apply(
        PlayerReverseState& state, bool newReverse,
        const PlayerReverseCallbacks& callbacks);
};

} // namespace falkana::gameplay
