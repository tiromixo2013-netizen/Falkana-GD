#include "PortalTransition.h"
#include <cmath>
int main() {
    using namespace falkana::gameplay;
    PortalState s{};
    auto r = PortalTransition::apply(s, {PortalEffect::SetMode, PlayerMode::Ship});
    if (!r.accepted || !r.modeChanged || s.mode != PlayerMode::Ship) return 1;
    r = PortalTransition::apply(s, {PortalEffect::SetGravity, PlayerMode::Cube, true});
    if (!r.gravityChanged || !s.gravityFlipped) return 2;
    r = PortalTransition::apply(s, {PortalEffect::SetGravity, PlayerMode::Cube, true});
    if (r.gravityChanged) return 3;
    r = PortalTransition::apply(s, {PortalEffect::SetMini, PlayerMode::Cube, true});
    if (!r.sizeChanged || !s.mini) return 4;
    r = PortalTransition::apply(s, {PortalEffect::Teleport, PlayerMode::Cube, false, 120.0, -35.0});
    if (!r.teleported || s.x != 120.0 || s.y != -35.0) return 5;
    return 0;
}
