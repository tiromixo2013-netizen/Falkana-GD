#include "falkana/gameplay/ground_object_state.hpp"

namespace falkana::gameplay {

void updateLastGroundObject(GroundObjectState& player, const GroundObjectView* object) noexcept {
    if (object == nullptr) {
        return;
    }

    player.lastGroundObject = object->handle;
    if (object->hasPrimaryGroundFlag) {
        player.groundFlagTimer = 2U;
    }
    if (object->hasSecondaryGroundFlag) {
        player.secondaryGroundFlagTimer = 2U;
    }
}

} // namespace falkana::gameplay
