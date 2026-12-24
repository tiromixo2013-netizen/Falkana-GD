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
    inputs.normalizedDelta = 0.4;
    inputs.movementDelta = 0.3;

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

    std::vector<float> frameDeltas, normalizedDeltas, movementDeltas;
    std::size_t firstSubstepResets = 0;
    GameLayerSimulationCallbacks callbacks;
    callbacks.applySubstepDeltas = [&](float frame, float normalized, float movement) {
        frameDeltas.push_back(frame);
        normalizedDeltas.push_back(normalized);
        movementDeltas.push_back(movement);
    };
    callbacks.frameStep.advanceInternalTime = [&](float delta) { frameDeltas.push_back(delta); };
    callbacks.frameStep.clearMovementAndActionTrees = [&] { ++firstSubstepResets; };

    auto result = GameLayerSimulationRunner::run(inputs, options, callbacks);
    assert(result.executed && result.plan.valid && result.plan.count == 2);
    assert(frameDeltas.size() == 4);
    assert(std::fabs(frameDeltas[0] - 0.25F) < 0.0001F);
    assert(std::fabs(frameDeltas[1] - 0.25F) < 0.0001F);
    assert(std::fabs(frameDeltas[2] - 0.25F) < 0.0001F);
    assert(std::fabs(frameDeltas[3] - 0.25F) < 0.0001F);
    assert(normalizedDeltas.size() == 2 && movementDeltas.size() == 2);
    assert(std::fabs(normalizedDeltas[0] - 0.2F) < 0.0001F);
    assert(std::fabs(movementDeltas[0] - 0.15F) < 0.0001F);
    assert(firstSubstepResets == 1);

    inputs.halvePerStepDeltasForButton = true;
    frameDeltas.clear(); normalizedDeltas.clear(); movementDeltas.clear();
    result = GameLayerSimulationRunner::run(inputs, options, callbacks);
    assert(result.executed && result.plan.count == 2);
    assert(std::fabs(normalizedDeltas[0] - 0.1F) < 0.0001F);
    assert(std::fabs(movementDeltas[0] - 0.075F) < 0.0001F);

    inputs.baseFrameInterval = 0.0;
    frameDeltas.clear();
    result = GameLayerSimulationRunner::run(inputs, options, callbacks);
    assert(!result.executed && frameDeltas.empty());
}
