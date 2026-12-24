#include "falkana/gameplay/game_layer_simulation_runner.hpp"

namespace falkana::gameplay {

GameLayerSimulationResult GameLayerSimulationRunner::run(
    const GameLayerSubstepInputs& inputs,
    GameLayerFrameStepOptions options,
    const GameLayerFrameStepCallbacks& callbacks) {
    GameLayerSimulationResult result;
    result.plan = GameLayerSubstepPlanner::plan(inputs);
    if (!result.plan.valid) return result;

    options.deltaSeconds = static_cast<float>(result.plan.frameDeltaPerStep);
    for (std::size_t step = 0; step < result.plan.count; ++step) {
        options.firstSubstep = (step == 0);
        GameLayerFrameStep::run(options, callbacks);
    }
    result.executed = true;
    return result;
}

} // namespace falkana::gameplay
