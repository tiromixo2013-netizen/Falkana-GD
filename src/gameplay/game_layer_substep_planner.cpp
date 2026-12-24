#include "falkana/gameplay/game_layer_substep_planner.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace falkana::gameplay {

GameLayerSubstepPlan GameLayerSubstepPlanner::plan(
    const GameLayerSubstepInputs& inputs) noexcept {
    GameLayerSubstepPlan result;

    const double values[] = {
        inputs.modifiedDeltaSeconds, inputs.baseFrameInterval,
        inputs.recoveredScaleConstant, inputs.frameDelta,
        inputs.normalizedDelta, inputs.movementDelta
    };
    for (double value : values) {
        if (!std::isfinite(value)) return result;
    }
    if (inputs.modifiedDeltaSeconds < 0.0 ||
        inputs.baseFrameInterval <= 0.0 ||
        inputs.recoveredScaleConstant < 0.0) return result;

    const double denominator = std::min(inputs.baseFrameInterval, 1.0);
    const double rawCount =
        inputs.modifiedDeltaSeconds * inputs.recoveredScaleConstant /
        denominator * 4.0;
    // The original ARM64 path truncates through a signed 32-bit int before storing the count.
    if (!std::isfinite(rawCount) ||
        rawCount > static_cast<double>(std::numeric_limits<int>::max()))
        return result;

    const double truncated = std::trunc(rawCount);
    result.count = truncated < 1.0 ? 1U : static_cast<std::size_t>(truncated);

    double divisor = static_cast<double>(result.count);
    if (inputs.halvePerStepDeltasForButton) divisor *= 2.0;
    result.frameDeltaPerStep = inputs.frameDelta / divisor;
    result.normalizedDeltaPerStep = inputs.normalizedDelta / divisor;
    result.movementDeltaPerStep = inputs.movementDelta / divisor;
    result.valid = std::isfinite(result.frameDeltaPerStep) &&
        std::isfinite(result.normalizedDeltaPerStep) &&
        std::isfinite(result.movementDeltaPerStep);
    if (!result.valid) return GameLayerSubstepPlan{};
    return result;
}

} // namespace falkana::gameplay
