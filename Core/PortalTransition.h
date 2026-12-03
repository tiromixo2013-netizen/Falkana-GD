#pragma once

namespace falkana::gameplay {

enum class PlayerMode : int { Cube=0, Ship=1, Ball=2, UFO=3, Wave=4, Robot=5, Spider=6, Swing=7 };

enum class PortalEffect : int {
    SetMode,
    SetGravity,
    SetMirror,
    SetDual,
    SetMini,
    Teleport
};

struct PortalState {
    PlayerMode mode{PlayerMode::Cube};
    bool gravityFlipped{false};
    bool mirrored{false};
    bool dual{false};
    bool mini{false};
    double x{0.0};
    double y{0.0};
};

struct PortalCommand {
    PortalEffect effect{PortalEffect::SetMode};
    PlayerMode mode{PlayerMode::Cube};
    bool enabled{false};
    double targetX{0.0};
    double targetY{0.0};
};

struct PortalApplyResult {
    bool accepted{false};
    bool modeChanged{false};
    bool gravityChanged{false};
    bool mirrorChanged{false};
    bool dualChanged{false};
    bool sizeChanged{false};
    bool teleported{false};
};

class PortalTransition final {
public:
    // Applies state only. Scene effects, player animation, sound, and Axmol callbacks
    // belong to the engine adapter and are deliberately not simulated here.
    static PortalApplyResult apply(PortalState& state, const PortalCommand& command) noexcept;
};

}
