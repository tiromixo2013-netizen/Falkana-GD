#include "Gd22MovementModeRules.h"

#include <cassert>

using falkana::gameplay::gd22081::PlayerModeFlags;
using falkana::gameplay::gd22081::flipMod;
using falkana::gameplay::gd22081::isFlying;
using falkana::gameplay::gd22081::isInNormalMode;

int main() {
    const PlayerModeFlags normal{};
    assert(!isFlying(normal));
    assert(isInNormalMode(normal));
    assert(flipMod(normal) == 1);

    PlayerModeFlags flags{};
    flags.isShip = true;
    assert(isFlying(flags));
    assert(!isInNormalMode(flags));
    flags = {};
    flags.isBird = true;
    assert(isFlying(flags));
    flags = {};
    flags.isSwing = true;
    assert(isFlying(flags));
    flags = {};
    flags.fallingFlag99c = true;
    assert(isFlying(flags));

    flags = {};
    flags.modeFlag993 = true;
    assert(!isFlying(flags));
    assert(!isInNormalMode(flags));
    flags = {};
    flags.modeFlag995 = true;
    assert(!isInNormalMode(flags));
    flags = {};
    flags.modeFlag996 = true;
    assert(!isInNormalMode(flags));

    flags = {};
    flags.gravityFlipped = true;
    assert(flipMod(flags) == -1);
    flags.gravityFlipped = false;
    assert(flipMod(flags) == 1);

    // Each normal-mode exclusion is independent and must suppress the predicate.
    for (int bit = 0; bit < 7; ++bit) {
        flags = {};
        switch (bit) {
        case 0: flags.isShip = true; break;
        case 1: flags.isBird = true; break;
        case 2: flags.isSwing = true; break;
        case 3: flags.fallingFlag99c = true; break;
        case 4: flags.modeFlag993 = true; break;
        case 5: flags.modeFlag995 = true; break;
        case 6: flags.modeFlag996 = true; break;
        }
        assert(!isInNormalMode(flags));
    }
    return 0;
}
