#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Branch-faithful control-flow port of PlayerObject::deactivateStreak(bool).
// Raw field names remain offset-based until their broader semantics are proven.
struct Gd22DeactivateStreakState {
    std::uint8_t flag901{0}; // PlayerObject +0x901
    std::uint8_t streakActive950{0}; // PlayerObject +0x950
    std::uint8_t fadeSelector7c4{0}; // PlayerObject +0x7c4
};

// The native routine calls fadeOutStreak2 with one of two constants.
// Keep the exact constant identity, not guessed duration/meaning.
enum class Gd22StreakFadeConstant : std::uint8_t {
    NativeConstant729a10,
    NativeConstant729a0c
};

struct Gd22DeactivateStreakPlan {
    bool stopStroke{false};
    bool fadeOutStreak{false};
    Gd22StreakFadeConstant fadeConstant{
        Gd22StreakFadeConstant::NativeConstant729a10
    };
};

class Gd22DeactivateStreak final {
public:
    static Gd22DeactivateStreakPlan apply(
        Gd22DeactivateStreakState& state, bool argument) noexcept {
        Gd22DeactivateStreakPlan plan;

        // Native: if ((byte)(this + 0x901) <= argument) stopStroke().
        plan.stopStroke = state.flag901 <= static_cast<std::uint8_t>(argument);

        if (state.streakActive950 == 0) {
            return plan;
        }

        state.streakActive950 = 0;
        plan.fadeOutStreak = true;
        plan.fadeConstant = state.fadeSelector7c4 == 0
            ? Gd22StreakFadeConstant::NativeConstant729a10
            : Gd22StreakFadeConstant::NativeConstant729a0c;
        return plan;
    }
};

} // namespace falkana::gameplay
