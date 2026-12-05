#include "Gd22SlopeVelocity.h"

#include <cmath>

int main() {
    using falkana::gameplay::Gd22SlopeVelocity;
    const auto near = [](float a, float b) { return std::abs(a - b) < 1e-6f; };

    if (!near(Gd22SlopeVelocity::apply(10.0f, 0.10), 10.0f)) return 1;
    if (!near(Gd22SlopeVelocity::apply(10.0f, 0.05), 5.0f)) return 2;
    if (!near(Gd22SlopeVelocity::apply(10.0f, 0.02), 4.0f)) return 3;
    if (!near(Gd22SlopeVelocity::apply(10.0f, -0.25), 4.0f)) return 4;
    if (!near(Gd22SlopeVelocity::apply(-10.0f, 0.05), -5.0f)) return 5;
    return 0;
}
