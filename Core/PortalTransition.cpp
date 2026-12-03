#include "PortalTransition.h"

namespace falkana::gameplay {

PortalApplyResult PortalTransition::apply(PortalState& state, const PortalCommand& command) noexcept {
    PortalApplyResult result{};
    result.accepted = true;

    switch (command.effect) {
    case PortalEffect::SetMode:
        result.modeChanged = state.mode != command.mode;
        state.mode = command.mode;
        break;
    case PortalEffect::SetGravity:
        result.gravityChanged = state.gravityFlipped != command.enabled;
        state.gravityFlipped = command.enabled;
        break;
    case PortalEffect::SetMirror:
        result.mirrorChanged = state.mirrored != command.enabled;
        state.mirrored = command.enabled;
        break;
    case PortalEffect::SetDual:
        result.dualChanged = state.dual != command.enabled;
        state.dual = command.enabled;
        break;
    case PortalEffect::SetMini:
        result.sizeChanged = state.mini != command.enabled;
        state.mini = command.enabled;
        break;
    case PortalEffect::Teleport:
        state.x = command.targetX;
        state.y = command.targetY;
        result.teleported = true;
        break;
    default:
        result.accepted = false;
        break;
    }

    return result;
}

}
