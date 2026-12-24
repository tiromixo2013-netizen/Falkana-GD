#include "falkana/gameplay/game_layer_simulation_runner.hpp"
#include <cassert>
#include <cmath>
#include <vector>

using namespace falkana::gameplay;

int main() {
    GameLayerSubstepInputs inputs;
    inputs.modifiedDeltaSeconds = 0.5;
    inputs.baseFrameInterval = 1.0;
    inputs.recoveredScaleConstant = 1.0;
    inputs.frameDelta = 0.5;
    inputs.normalizedDelta = 0.5;
    inputs.movementDelta = 0.5;

    GameLayerFrameStepOptions options;
    options.activePlayerCount = 0;
    options.updateSpawnObjects = false;
    options.updateRotations = false;
    options.savePositions = false;
    options.updatePortals = false;
    options.updateCollisionBlocks = false;
    options.processStateTriggers = false;
    options.updateCamera = false;
    options.testCheckpoints = false;

    std::vector<float> deltas;
    std::vector<bool> firstFlags;
    GameLayerFrameStepCallbacks callbacks;
    callbacks.advanceInternalTime = [&](float delta) { deltas.push_back(delta); };
    callbacks.layerVirtualUpdate = [](float) {};

    auto result = GameLayerSimulationRunner::run(inputs, options, callbacks);
    assert(result.executed && result.plan.valid && result.plan.count == 2);
    assert(deltas.size() == 2 && firstFlags.empty());
    assert(std::fabs(deltas[0] - 0.25F) < 0.0001F);
    assert(std::fabs(deltas[1] - 0.25F) < 0.0001F);

    inputs.baseFrameInterval = 0.0;
    deltas.clear();
    result = GameLayerSimulationRunner::run(inputs, options, callbacks);
    assert(!result.executed && deltas.empty());
}
