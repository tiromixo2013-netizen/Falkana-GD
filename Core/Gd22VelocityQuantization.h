#pragma once

namespace falkana::gameplay {

// Reproduces the quantization sequence observed in Geometry Dash 2.2081
// ARM64 PlayerObject::setYVelocity (0x00722ad0).
class Gd22VelocityQuantization {
public:
    static double apply(double velocity);
};

} // namespace falkana::gameplay
