#pragma once

#include <functional>

namespace falkana::gameplay {

// Ordered adapter contract for GJBaseGameLayer::processMoveActionsStep
// (Geometry Dash 2.2081 Android ARM64 ELF 0x0089d1b4, 304 bytes).
// The adapter preserves native call order; each callback must implement the
// corresponding original manager operation rather than substitute physics.
struct Gd22MoveActionsStepCallbacks {
    std::function<void()> resetStepCounters;
    std::function<void()> markMoveCommandNodes;
    std::function<void(float)> processDynamicBeforeTransforms;
    std::function<void(bool)> processTransformActions;
    std::function<void()> processRotationActions;
    std::function<void(float)> processDynamicAfterTransforms;
    std::function<void()> processMoveActions;
    std::function<void(float)> processPlayerFollowActions;
    std::function<void(float)> processAdvancedFollowActions;
    std::function<void()> processFollowActions;
    std::function<void(float, bool)> processAreaActions;
    std::function<void()> quickUpdatePendingObjects;
    std::function<bool()> shouldQuickUpdatePendingObjects;
};

inline bool gd22ProcessMoveActionsStep(
    float delta,
    bool finalStep,
    const Gd22MoveActionsStepCallbacks& cb) {
    if (!cb.resetStepCounters || !cb.markMoveCommandNodes ||
        !cb.processDynamicBeforeTransforms || !cb.processTransformActions ||
        !cb.processRotationActions || !cb.processDynamicAfterTransforms ||
        !cb.processMoveActions || !cb.processPlayerFollowActions ||
        !cb.processAdvancedFollowActions || !cb.processFollowActions ||
        !cb.processAreaActions || !cb.shouldQuickUpdatePendingObjects ||
        !cb.quickUpdatePendingObjects)
        return false;

    cb.resetStepCounters();
    cb.markMoveCommandNodes();
    cb.processDynamicBeforeTransforms(delta);
    cb.processTransformActions(finalStep);
    cb.processRotationActions();
    cb.processDynamicAfterTransforms(delta);
    cb.processMoveActions();
    cb.processPlayerFollowActions(delta);
    cb.processAdvancedFollowActions(delta);
    cb.processFollowActions();
    cb.processAreaActions(delta, finalStep);
    if (cb.shouldQuickUpdatePendingObjects())
        cb.quickUpdatePendingObjects();
    return true;
}

} // namespace falkana::gameplay
