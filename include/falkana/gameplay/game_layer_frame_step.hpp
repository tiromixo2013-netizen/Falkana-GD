#pragma once
#include <cstddef>
#include <functional>

namespace falkana::gameplay {

// Call-order adapter for the recovered GJBaseGameLayer::update simulation loop.
// Algorithms and raw game-state predicates remain supplied by the host integration.
struct GameLayerFrameStepCallbacks {
    std::function<void()> clearPerStepEventAccumulators;
    std::function<void(float)> advanceInternalTime;
    std::function<void()> clearMovementAndActionTrees;
    std::function<void()> updateSpawnTriggerScheduling;
    std::function<void()> applyTimeModifiers;
    std::function<void(float)> layerVirtualUpdate;
    std::function<void(float)> processQueuedCommands;
    std::function<void(std::size_t)> resetPlayerRingAndCollisionState;
    std::function<void()> effectsPreCollision;
    std::function<void()> capturePlayerMovementAndPrepareMoveActions;
    std::function<void()> processMoveActions;
    std::function<void()> effectsPostMove;
    std::function<void()> layerPostMove;
    // Copies the original two 8-byte player-control fields (+0x9A8/+0x9B0)
    // from player 1 to player 2 before either player's internal actions.
    std::function<void()> synchronizeSecondaryPlayerControlState;
    std::function<void(std::size_t)> updatePlayerInternalActions;
    std::function<void(std::size_t)> updatePlayer;
    std::function<bool(std::size_t)> shouldCheckPlayerCollisions;
    std::function<void(std::size_t)> checkPlayerCollisions;
    std::function<void(std::size_t)> updatePlayerSpecial;
    std::function<void()> updateSpawnObjects;
    std::function<void()> updateRotations;
    std::function<void()> capturePlayerPositions;
    std::function<void()> saveObjectPositions;
    std::function<void()> updatePortalBounds;
    std::function<void()> updateCollisionBlocks;
    std::function<void()> effectsPostCollision;
    std::function<void()> checkPlayerRepulsion;
    std::function<void()> processStateObjects;
    std::function<void()> processStateTriggers;
    std::function<void()> updateTweenActions;
    std::function<void()> updateCamera;
    std::function<void()> layerPostSimulation;
    std::function<void()> testCheckpoints;
};

struct GameLayerFrameStepOptions {
    float deltaSeconds{};
    std::size_t activePlayerCount{1};
    bool firstSubstep{};
    bool halfTick{true}; // original GJBaseGameLayer half-tick branch
    bool suppressPlayerSimulationBranch{}; // raw +0x32AA gate
    bool updateSpawnObjects{true};
    bool updateRotations{true};
    bool savePositions{true};
    bool updatePortals{true};
    bool updateCollisionBlocks{true};
    bool processStateTriggers{true};
    bool updateCamera{true};
    bool testCheckpoints{true};
};

class GameLayerFrameStep {
public:
    // Executes the recovered high-level order for one simulation substep.
    static void run(const GameLayerFrameStepOptions& options,
                    const GameLayerFrameStepCallbacks& callbacks);
};

} // namespace falkana::gameplay
