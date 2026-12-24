#include "ObjectCollision.h"

#include <cmath>

int main() {
    using falkana::gameplay::ObjectCollision;
    using falkana::gameplay::Rect;

    const auto near = [](double a, double b) {
        return std::abs(a - b) < 1e-9;
    };
    const Rect slope{0.0, 0.0, 30.0, 30.0};

    // GDP 2.2 GameObject::slopeYPos reference cases.
    if (!near(ObjectCollision::slopeY(slope, 5.0, true, false, false), 5.0)) return 1;
    if (!near(ObjectCollision::slopeY(slope, 5.0, false, false, false), 25.0)) return 2;
    if (!near(ObjectCollision::slopeY(slope, 25.0, true, false, false), 25.0)) return 3;
    if (!near(ObjectCollision::slopeY(slope, 25.0, false, false, false), 5.0)) return 4;

    // Preserve the original extrapolation behavior outside the slope bounds.
    if (!near(ObjectCollision::slopeY(slope, -10.0, true, false, false), -10.0)) return 5;
    if (!near(ObjectCollision::slopeY(slope, -10.0, false, false, false), 40.0)) return 6;
    if (!near(ObjectCollision::slopeY(slope, 40.0, true, false, false), 40.0)) return 7;
    if (!near(ObjectCollision::slopeY(slope, 40.0, false, false, false), -10.0)) return 8;

    // Hazard offset is applied after the slope projection.
    if (!near(ObjectCollision::slopeY(slope, 15.0, true, true, false), 19.0)) return 9;
    if (!near(ObjectCollision::slopeY(slope, 15.0, true, true, true), 11.0)) return 10;

    // Invalid geometry follows Falkana's explicit invalid-rectangle policy.
    if (!near(ObjectCollision::slopeY(Rect{1.0, 2.0, 0.0, 30.0}, 15.0, true, false, false), 2.0)) return 11;
    return 0;
}
