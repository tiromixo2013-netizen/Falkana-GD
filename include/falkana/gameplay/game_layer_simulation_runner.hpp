#pragma once
#include "falkana/gameplay/game_layer_frame_step.hpp"
#include "falkana/gameplay/game_layer_substep_planner.hpp"

namespace falkana::gameplay {

struct GameLayerSimulationResult {
    GameLayerSubstepPlan plan{};
    bool executed{};
};

class GameLayerSimulationRunner {
public:
    // Plans and executes all substeps. Unknown original scale constants remain explicit inputs.
    static GameLayerSimulationResult run(
        const GameLayerSubstepInputs& inputs,
        GameLayerFrameStepOptions options,
        const GameLayerFrameStepCallbacks& callbacks);
};

} // namespace falkana::gameplay
