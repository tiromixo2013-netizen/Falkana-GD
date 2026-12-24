#include "falkana/gameplay/game_layer_move_actions.hpp"

namespace falkana::gameplay {

void GameLayerMoveActionStep::run(
    float deltaSeconds, bool finalStep,
    const MoveActionStepCallbacks& callbacks) {
    if (callbacks.markQueuedMoveCommands)
        callbacks.markQueuedMoveCommands();
    if (callbacks.dynamicObjectActionsBefore)
        callbacks.dynamicObjectActionsBefore(deltaSeconds);
    if (callbacks.transformActions)
        callbacks.transformActions(finalStep);
    if (callbacks.rotationActions)
        callbacks.rotationActions();
    if (callbacks.dynamicObjectActionsAfter)
        callbacks.dynamicObjectActionsAfter(deltaSeconds);
    if (callbacks.moveActions)
        callbacks.moveActions();
    if (callbacks.playerFollowActions)
        callbacks.playerFollowActions(deltaSeconds);
    if (callbacks.advancedFollowActions)
        callbacks.advancedFollowActions(deltaSeconds);
    if (callbacks.followActions)
        callbacks.followActions();
    if (callbacks.areaActions)
        callbacks.areaActions(deltaSeconds, finalStep);
    if (callbacks.dualPlayerMode && callbacks.changedObjectCount > 0 &&
        callbacks.quickUpdateChangedObjects)
        callbacks.quickUpdateChangedObjects();
}

} // namespace falkana::gameplay
