#include "falkana/gameplay/game_layer_move_actions.hpp"
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<int> order;
    bool transformFinal = false;
    bool areaFinal = false;
    MoveActionStepCallbacks callbacks;
    callbacks.markQueuedMoveCommands = [&] { order.push_back(0); };
    callbacks.dynamicObjectActionsBefore = [&](float dt) {
        assert(dt == 0.25f); order.push_back(1);
    };
    callbacks.transformActions = [&](bool finalStep) {
        transformFinal = finalStep; order.push_back(2);
    };
    callbacks.rotationActions = [&] { order.push_back(3); };
    callbacks.dynamicObjectActionsAfter = [&](float) { order.push_back(4); };
    callbacks.moveActions = [&] { order.push_back(5); };
    callbacks.playerFollowActions = [&](float) { order.push_back(6); };
    callbacks.advancedFollowActions = [&](float) { order.push_back(7); };
    callbacks.followActions = [&] { order.push_back(8); };
    callbacks.areaActions = [&](float, bool finalStep) {
        areaFinal = finalStep; order.push_back(9);
    };
    callbacks.dualPlayerMode = true;
    callbacks.changedObjectCount = 2;
    callbacks.quickUpdateChangedObjects = [&] { order.push_back(10); };

    GameLayerMoveActionStep::run(0.25f, true, callbacks);
    assert((order == std::vector<int>{0,1,2,3,4,5,6,7,8,9,10}));
    assert(transformFinal && areaFinal);

    order.clear();
    callbacks.dualPlayerMode = false;
    GameLayerMoveActionStep::run(0.25f, false, callbacks);
    assert((order == std::vector<int>{0,1,2,3,4,5,6,7,8,9}));
    assert(!transformFinal && !areaFinal);
}
