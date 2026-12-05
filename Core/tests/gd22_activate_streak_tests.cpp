#include "Gd22ActivateStreak.h"

#include <cassert>

int main() {
    using namespace falkana::gameplay;

    Gd22ActivateStreakState state{};
    auto blockedByFlip = Gd22ActivateStreak::apply(
        state, {.levelFlipping = true, .gameManagerFlag25a = 0});
    assert(!blockedByFlip.activate);
    assert(state.streakActive950 == 0);

    auto blockedByManager = Gd22ActivateStreak::apply(
        state, {.levelFlipping = false, .gameManagerFlag25a = 1});
    assert(!blockedByManager.activate);

    state.streakBlocked70b = 1;
    auto blockedByPlayerFlag = Gd22ActivateStreak::apply(
        state, {.levelFlipping = false, .gameManagerFlag25a = 0});
    assert(!blockedByPlayerFlag.activate);
    assert(state.streakActive950 == 0);

    state.streakBlocked70b = 0;
    state.hardStreakMode994 = 0;
    auto normal = Gd22ActivateStreak::apply(
        state, {.levelFlipping = false, .gameManagerFlag25a = 0});
    assert(normal.activate);
    assert(normal.resumeMotionStreak);
    assert(!normal.prepareHardStreak);
    assert(!normal.resumeHardStreak);
    assert(state.streakActive950 == 1);

    state.streakActive950 = 0;
    state.hardStreakMode994 = 1;
    auto hard = Gd22ActivateStreak::apply(
        state, {.levelFlipping = false, .gameManagerFlag25a = 0});
    assert(hard.activate);
    assert(hard.prepareHardStreak);
    assert(hard.copyPlayerPositionToHardStreak);
    assert(hard.stopHardStreakActions);
    assert(hard.invokeHardStreakVirtual380);
    assert(hard.hardStreakVirtual380Argument == -1);
    assert(hard.resumeHardStreak);
    assert(state.streakActive950 == 1);

    return 0;
}
