#pragma once

namespace falkana::gameplay {

// Reproduces PlayerObject::getModifiedSlopeYVel from Geometry Dash 2.2081
// ARM64. The caller supplies the base slope velocity and the difference
// (PlayerObject + 0xa70) - (PlayerObject + 0x580).
class Gd22SlopeVelocity {
public:
    static float apply(float baseVelocity, double slopeDifference) noexcept;
};

} // namespace falkana::gameplay
