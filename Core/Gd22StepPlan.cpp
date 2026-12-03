#include "Gd22StepPlan.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace falkana::core {

Gd22StepPlan Gd22StepPlan::make(double modifiedFrameDelta, double timewarp) {
    if (!std::isfinite(modifiedFrameDelta) || modifiedFrameDelta < 0.0) {
        throw std::invalid_argument("modifiedFrameDelta must be finite and non-negative");
    }
    if (!std::isfinite(timewarp) || timewarp <= 0.0) {
        throw std::invalid_argument("timewarp must be finite and greater than zero");
    }

    // GDP: int stepCount = fmax(1.0, (delta * 240.0) / fmin(m_timewarp, 1));
    // The positive floating result is converted to int (truncation toward zero).
    const double rawSteps = std::max(
        1.0, (modifiedFrameDelta * 240.0) / std::min(timewarp, 1.0));
    if (rawSteps > static_cast<double>(std::numeric_limits<int>::max())) {
        throw std::overflow_error("Geometry Dash step count exceeds int range");
    }

    Gd22StepPlan plan{};
    plan.stepCount = static_cast<int>(rawSteps);
    const double steps = static_cast<double>(plan.stepCount);
    plan.physicsDelta = modifiedFrameDelta / steps;
    plan.physicsSecond = (modifiedFrameDelta * 60.0) / steps;
    plan.warpedPhysicsDelta = (modifiedFrameDelta / timewarp) / steps;
    return plan;
}

} // namespace falkana::core
