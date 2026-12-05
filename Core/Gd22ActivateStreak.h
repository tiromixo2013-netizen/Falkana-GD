#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Branch-faithful control-flow port of PlayerObject::activateStreak().
// Raw state fields remain offset-based until wider object-layout validation.
struct Gd22ActivateStreakState {
    std::uint8_t streakBlocked70b{0}; // PlayerObject +0x70b
    std::uint8_t streakActive950{0};  // PlayerObject +0x950
    std::uint8_t hardStreakMode994{0}; // PlayerObject +0x994
};

struct Gd22ActivateStreakInputs {
    bool levelFlipping{false};
    std::uint8_t gameManagerFlag25a{0}; // GameManager +0x25a
};

struct Gd22ActivateStreakPlan {
    bool activate{false};
    bool resumeMotionStreak{false};
    bool prepareHardStreak{false};
    bool copyPlayerPositionToHardStreak{false};
    bool stopHardStreakActions{false};
    bool invokeHardStreakVirtual380{false};
    std::int32_t hardStreakVirtual380Argument{0};
    bool resumeHardStreak{false};
};

class Gd22ActivateStreak final {
public:
    static Gd22ActivateStreakPlan apply(
        Gd22ActivateStreakState& state,
        const Gd22ActivateStreakInputs& inputs) noexcept {
        Gd22ActivateStreakPlan plan;

        // Native gate: !levelFlipping && !GameManager[+0x25a] && !this[+0x70b].
        if (inputs.levelFlipping || inputs.gameManagerFlag25a != 0 ||
            state.streakBlocked70b != 0) {
            return plan;
        }

        state.streakActive950 = 1;
        plan.activate = true;
        plan.resumeMotionStreak = true;

        // The native hard-streak branch is conditional on byte +0x994.
        if (state.hardStreakMode994 != 0) {
            plan.prepareHardStreak = true;
            plan.copyPlayerPositionToHardStreak = true;
            plan.stopHardStreakActions = true;
            plan.invokeHardStreakVirtual380 = true;
            plan.hardStreakVirtual380Argument = -1;
            plan.resumeHardStreak = true;
        }
        return plan;
    }
};

} // namespace falkana::gameplay
