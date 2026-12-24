#include "falkana/gameplay/ground_object_state.hpp"

#include <cassert>
#include <cstdint>

using namespace falkana::gameplay;

int main() {
    GroundObjectState player{11U, 7U, 9U};

    updateLastGroundObject(player, nullptr);
    assert(player.lastGroundObject == 11U);
    assert(player.groundFlagTimer == 7U);
    assert(player.secondaryGroundFlagTimer == 9U);

    const GroundObjectView primary{22U, true, false};
    updateLastGroundObject(player, &primary);
    assert(player.lastGroundObject == 22U);
    assert(player.groundFlagTimer == 2U);
    assert(player.secondaryGroundFlagTimer == 9U);

    const GroundObjectView secondary{33U, false, true};
    updateLastGroundObject(player, &secondary);
    assert(player.lastGroundObject == 33U);
    assert(player.groundFlagTimer == 2U);
    assert(player.secondaryGroundFlagTimer == 2U);
    return 0;
}
