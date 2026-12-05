#include "Gd22DeactivateStreak.h"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    // Native comparison: with false only zero qualifies; with true 0 and 1 qualify.
    Gd22DeactivateStreakState state{0, 0, 0};
    auto plan = Gd22DeactivateStreak::apply(state, false);
    assert(plan.stopStroke);
    assert(!plan.fadeOutStreak);

    state.flag901 = 1;
    plan = Gd22DeactivateStreak::apply(state, false);
    assert(!plan.stopStroke);
    assert(!plan.fadeOutStreak);
    plan = Gd22DeactivateStreak::apply(state, true);
    assert(plan.stopStroke);

    // Inactive streak returns after the optional stopStroke call.
    state = {2, 0, 1};
    plan = Gd22DeactivateStreak::apply(state, true);
    assert(!plan.stopStroke);
    assert(!plan.fadeOutStreak);
    assert(state.streakActive950 == 0);

    // Active streak clears +0x950 and selects the native +0x729a10 constant.
    state = {2, 1, 0};
    plan = Gd22DeactivateStreak::apply(state, false);
    assert(!plan.stopStroke);
    assert(plan.fadeOutStreak);
    assert(state.streakActive950 == 0);
    assert(plan.fadeConstant == Gd22StreakFadeConstant::NativeConstant729a10);

    // Nonzero +0x7c4 selects the other native constant.
    state = {2, 1, 1};
    plan = Gd22DeactivateStreak::apply(state, false);
    assert(plan.fadeOutStreak);
    assert(state.streakActive950 == 0);
    assert(plan.fadeConstant == Gd22StreakFadeConstant::NativeConstant729a0c);

    // Reapplying after deactivation does not request another fade.
    plan = Gd22DeactivateStreak::apply(state, false);
    assert(!plan.fadeOutStreak);
    return 0;
}
