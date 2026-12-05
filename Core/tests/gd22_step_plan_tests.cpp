#include "Gd22DirectPortBatch.h"

#include <cmath>
#include <iostream>
#include <stdexcept>

static bool near(double a, double b, double epsilon = 1e-10) {
    return std::abs(a - b) <= epsilon;
}

int main() {
    using falkana::core::Gd22StepPlan;
    constexpr double frame = 1.0 / 60.0;

    const auto normal = Gd22StepPlan::make(frame, 1.0);
    if (normal.stepCount != 4 ||
        !near(normal.physicsDelta, 1.0 / 240.0) ||
        !near(normal.physicsSecond, 0.25) ||
        !near(normal.warpedPhysicsDelta, 1.0 / 240.0)) {
        std::cerr << "normal 240 Hz subdivision failed\n";
        return 1;
    }

    const auto slow = Gd22StepPlan::make(frame, 0.5);
    if (slow.stepCount != 8 ||
        !near(slow.physicsDelta, 1.0 / 480.0) ||
        !near(slow.physicsSecond, 0.125) ||
        !near(slow.warpedPhysicsDelta, 1.0 / 240.0)) {
        std::cerr << "slow timewarp subdivision failed\n";
        return 2;
    }

    const auto fast = Gd22StepPlan::make(frame, 2.0);
    if (fast.stepCount != 4 ||
        !near(fast.physicsDelta, 1.0 / 240.0) ||
        !near(fast.physicsSecond, 0.25) ||
        !near(fast.warpedPhysicsDelta, 1.0 / 480.0)) {
        std::cerr << "fast timewarp subdivision failed\n";
        return 3;
    }

    // The decompiled expression converts the positive step count to int.
    const auto fractional = Gd22StepPlan::make(0.01, 1.0);
    if (fractional.stepCount != 2 ||
        !near(fractional.physicsDelta, 0.005) ||
        !near(fractional.physicsSecond, 0.3) ||
        !near(fractional.warpedPhysicsDelta, 0.005)) {
        std::cerr << "fractional frame subdivision failed\n";
        return 4;
    }

    const auto zero = Gd22StepPlan::make(0.0, 1.0);
    if (zero.stepCount != 1 || zero.physicsDelta != 0.0 ||
        zero.physicsSecond != 0.0 || zero.warpedPhysicsDelta != 0.0) {
        std::cerr << "zero delta plan failed\n";
        return 5;
    }

    bool rejected = false;
    try { (void)Gd22StepPlan::make(frame, 0.0); }
    catch (const std::invalid_argument&) { rejected = true; }
    if (!rejected) return 6;

    return 0;
}
