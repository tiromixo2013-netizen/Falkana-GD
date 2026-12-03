#pragma once

namespace falkana::core {

// One frame's subdivision plan, matching the timing domains observed in
// GDP's decompiled Geometry Dash 2.2 GJBaseGameLayer::update loop.
struct Gd22StepPlan {
    int stepCount{1};
    double physicsDelta{0.0};
    double physicsSecond{0.0};
    double warpedPhysicsDelta{0.0};

    static Gd22StepPlan make(double modifiedFrameDelta, double timewarp);
};

} // namespace falkana::core
