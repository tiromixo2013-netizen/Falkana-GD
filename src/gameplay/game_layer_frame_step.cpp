#include "falkana/gameplay/game_layer_frame_step.hpp"

namespace falkana::gameplay {
namespace {
template <class Callback, class... Args>
void invoke(const Callback& callback, Args&&... args) {
    if (callback) callback(static_cast<Args&&>(args)...);
}
}

void GameLayerFrameStep::run(
    const GameLayerFrameStepOptions& options,
    const GameLayerFrameStepCallbacks& callbacks) {
    invoke(callbacks.clearPerStepEventAccumulators);
    invoke(callbacks.advanceInternalTime, options.deltaSeconds);

    if (options.firstSubstep) {
        invoke(callbacks.clearMovementAndActionTrees);
        invoke(callbacks.updateSpawnTriggerScheduling);
    }

    invoke(callbacks.applyTimeModifiers);
    invoke(callbacks.layerVirtualUpdate, options.deltaSeconds);
    invoke(callbacks.processQueuedCommands, options.deltaSeconds);

    for (std::size_t player = 0; player < options.activePlayerCount; ++player)
        invoke(callbacks.resetPlayerRingAndCollisionState, player);

    invoke(callbacks.effectsPreCollision);
    invoke(callbacks.capturePlayerMovementAndPrepareMoveActions);
    invoke(callbacks.processMoveActions);
    invoke(callbacks.effectsPostMove);
    invoke(callbacks.layerPostMove);

    for (std::size_t player = 0; player < options.activePlayerCount; ++player) {
        invoke(callbacks.updatePlayerInternalActions, player);
        invoke(callbacks.updatePlayer, player);
        invoke(callbacks.checkPlayerCollisions, player);
        invoke(callbacks.updatePlayerSpecial, player);
    }

    if (options.updateSpawnObjects) invoke(callbacks.updateSpawnObjects);
    if (options.updateRotations) invoke(callbacks.updateRotations);
    if (options.savePositions) invoke(callbacks.saveObjectPositions);
    if (options.updatePortals) invoke(callbacks.updatePortalBounds);
    if (options.updateCollisionBlocks) invoke(callbacks.updateCollisionBlocks);

    invoke(callbacks.effectsPostCollision);
    invoke(callbacks.checkPlayerRepulsion);
    invoke(callbacks.processStateObjects);
    if (options.processStateTriggers) invoke(callbacks.processStateTriggers);
    invoke(callbacks.updateTweenActions);
    if (options.updateCamera) invoke(callbacks.updateCamera);
    invoke(callbacks.layerPostSimulation);
    if (options.testCheckpoints) invoke(callbacks.testCheckpoints);
}

} // namespace falkana::gameplay
