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

    if (options.updateCollisionBlocks && options.halfTick)
        invoke(callbacks.updateCollisionBlocks);

    if (!options.suppressPlayerSimulationBranch) {
        // The secondary PlayerObject receives these two field copies even when
        // dual mode is inactive; only its update/collision pass is conditional.
        invoke(callbacks.synchronizeSecondaryPlayerControlState);
        // ARM64 order: internal actions for every active player first, then
        // update/collision/special for player 1 followed by player 2.
        for (std::size_t player = 0; player < options.activePlayerCount; ++player)
            invoke(callbacks.updatePlayerInternalActions, player);

        for (std::size_t player = 0; player < options.activePlayerCount; ++player) {
            invoke(callbacks.updatePlayer, player);
            const bool shouldCheck = !callbacks.shouldCheckPlayerCollisions ||
                callbacks.shouldCheckPlayerCollisions(player);
            if (shouldCheck)
                invoke(callbacks.checkPlayerCollisions, player);
            invoke(callbacks.updatePlayerSpecial, player);
        }

        if (options.updateSpawnObjects && options.halfTick)
            invoke(callbacks.updateSpawnObjects);
        if (options.updateRotations) invoke(callbacks.updateRotations);
        if (options.savePositions) {
            invoke(callbacks.capturePlayerPositions);
            invoke(callbacks.saveObjectPositions);
        }
        if (options.updatePortals) invoke(callbacks.updatePortalBounds);
    }

    // Ghidra shows this branch when halfTick is set OR raw +0x32AA suppresses
    // the player-simulation branch.
    if (options.halfTick || options.suppressPlayerSimulationBranch) {
        invoke(callbacks.effectsPostCollision);
        invoke(callbacks.checkPlayerRepulsion);
        invoke(callbacks.processStateObjects);
        if (options.processStateTriggers) invoke(callbacks.processStateTriggers);
    }
    invoke(callbacks.updateTweenActions);
    if (options.updateCamera) invoke(callbacks.updateCamera);
    invoke(callbacks.layerPostSimulation);
    if (options.testCheckpoints) invoke(callbacks.testCheckpoints);
}

} // namespace falkana::gameplay
