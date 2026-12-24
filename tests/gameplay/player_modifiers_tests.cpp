#include "falkana/gameplay/player_modifiers.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    assert(PlayerModeModifiers::flipMod(false) == 1);
    assert(PlayerModeModifiers::flipMod(true) == -1);
    assert(PlayerModeModifiers::reverseMod(false) == 1);
    assert(PlayerModeModifiers::reverseMod(true) == -1);

    const RotationSnapConstants constants{-180.0F, 180.0F, 360.0F};
    float below = -181.0F;
    snapRotation360(below, constants);
    assert(below == 179.0F);

    float inside = 90.0F;
    snapRotation360(inside, constants);
    assert(inside == 90.0F);

    float above = 181.0F;
    snapRotation360(above, constants);
    assert(above == -179.0F);
    return 0;
}
