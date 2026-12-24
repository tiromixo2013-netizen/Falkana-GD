#pragma once

namespace falkana::gameplay {

enum class GroundJumpRoute {
    None,
    StandardJump,
    SpiderJump
};

// Inputs are the post-input-arbitration values used by GDP's updateJump.
// platformerSlideGatePassed represents the source's v19 condition after
// its preceding sliding-time reset logic has been applied.
struct Gd22GroundJumpInput {
    bool onGround{false};
    bool jumpBuffered{false};
    bool ringJumpState{false};
    bool robot{false};
    bool dashing{false};
    bool platformer{false};
    bool platformerSlideGatePassed{true};
    // updateJump() clears onGround on these platformer slope angles.
    bool onSlope{false};
    float slopeAngleRadians{0.0f};
    // Required for the 40..80 degree ice-slope branch; unknown fails closed.
    bool currentSlopeIceStateKnown{false};
    bool currentSlopeIsIceBlock{false};
    bool spider{false};
};

class Gd22GroundJumpEligibility final {
public:
    static GroundJumpRoute evaluate(const Gd22GroundJumpInput& input) noexcept;
};

} // namespace falkana::gameplay
