#pragma once
#include <cstddef>
#include <functional>

namespace falkana::gameplay {

// Callback seams for the observed GJBaseGameLayer::processMoveActionsStep order.
struct MoveActionStepCallbacks {
    std::function<void()> markQueuedMoveCommands;
    std::function<void(float)> dynamicObjectActionsBefore;
    std::function<void(bool)> transformActions;
    std::function<void()> rotationActions;
    std::function<void(float)> dynamicObjectActionsAfter;
    std::function<void()> moveActions;
    std::function<void(float)> playerFollowActions;
    std::function<void(float)> advancedFollowActions;
    std::function<void()> followActions;
    std::function<void(float, bool)> areaActions;
    std::function<void()> quickUpdateChangedObjects;
    bool dualPlayerMode{};
    std::size_t changedObjectCount{};
};

class GameLayerMoveActionStep {
public:
    // Executes the recovered coordinator order; subsystem algorithms stay injected.
    static void run(float deltaSeconds, bool finalStep,
                    const MoveActionStepCallbacks& callbacks);
};

} // namespace falkana::gameplay
