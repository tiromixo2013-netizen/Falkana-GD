#pragma once
#include "falkana/gameplay/game_layer_frame_step.hpp"
#include "falkana/gameplay/game_layer_substep_planner.hpp"
#include <functional>

namespace falkana::gameplay {

struct GameLayerSimulationCallbacks {
    GameLayerFrameStepCallbacks frameStep;
    // Supplies all three recovered per-substep delta channels to the host's player/move systems.
    std::function<void(float frameDelta, float normalizedDelta, float movementDelta)> applySubstepDeltas;
};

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
        const GameLayerSimulationCallbacks& callbacks);
};

} // namespace falkana::gameplay
