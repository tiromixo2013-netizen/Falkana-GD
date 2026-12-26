#include "falkana/gameplay/game_layer_frame_step.hpp"
#include <algorithm>
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<int> order;
    GameLayerFrameStepCallbacks cb;
    cb.clearPerStepEventAccumulators=[&]{order.push_back(0);};
    cb.advanceInternalTime=[&](float dt){assert(dt==0.125f);order.push_back(1);};
    cb.clearMovementAndActionTrees=[&]{order.push_back(2);};
    cb.updateSpawnTriggerScheduling=[&]{order.push_back(3);};
    cb.applyTimeModifiers=[&]{order.push_back(4);};
    cb.layerVirtualUpdate=[&](float){order.push_back(5);};
    cb.processQueuedCommands=[&](float){order.push_back(6);};
    cb.resetPlayerRingAndCollisionState=[&](std::size_t p){order.push_back(7+static_cast<int>(p));};
    cb.effectsPreCollision=[&]{order.push_back(9);};
    cb.capturePlayerMovementAndPrepareMoveActions=[&]{order.push_back(10);};
    cb.processMoveActions=[&]{order.push_back(11);};
    cb.effectsPostMove=[&]{order.push_back(12);};
    cb.layerPostMove=[&]{order.push_back(13);};
    cb.synchronizeSecondaryPlayerControlState=[&]{order.push_back(14);};
    cb.updatePlayerInternalActions=[&](std::size_t p){order.push_back(15+static_cast<int>(p));};
    cb.updatePlayer=[&](std::size_t p){order.push_back(17+static_cast<int>(p));};
    cb.shouldCheckPlayerCollisions=[](std::size_t){return true;};
    cb.checkPlayerCollisions=[&](std::size_t p){order.push_back(19+static_cast<int>(p));};
    cb.updatePlayerSpecial=[&](std::size_t p){order.push_back(21+static_cast<int>(p));};
    cb.updateSpawnObjects=[&]{order.push_back(23);};
    cb.updateRotations=[&]{order.push_back(24);};
    cb.capturePlayerPositions=[&]{order.push_back(36);};
    cb.saveObjectPositions=[&]{order.push_back(25);};
    cb.updatePortalBounds=[&]{order.push_back(26);};
    cb.updateCollisionBlocks=[&]{order.push_back(27);};
    cb.effectsPostCollision=[&]{order.push_back(28);};
    cb.checkPlayerRepulsion=[&]{order.push_back(29);};
    cb.processStateObjects=[&]{order.push_back(30);};
    cb.processStateTriggers=[&]{order.push_back(31);};
    cb.updateTweenActions=[&]{order.push_back(32);};
    cb.updateCamera=[&]{order.push_back(33);};
    cb.layerPostSimulation=[&]{order.push_back(34);};
    cb.testCheckpoints=[&]{order.push_back(35);};

    GameLayerFrameStepOptions options;
    options.deltaSeconds=0.125f;
    options.activePlayerCount=2;
    options.firstSubstep=true;
    options.halfTick=true;
    GameLayerFrameStep::run(options,cb);
    const std::vector<int> expected{0,1,2,3,4,5,6,7,8,9,10,11,12,13,
        27,14,15,16,17,19,21,18,20,22,23,24,36,25,26,28,29,30,31,32,33,34,35};
    assert(order==expected);

    order.clear();
    options.firstSubstep=false;
    options.halfTick=false;
    options.updateSpawnObjects=false;
    options.updateRotations=false;
    options.savePositions=false;
    options.updatePortals=false;
    options.updateCollisionBlocks=false;
    options.processStateTriggers=false;
    options.updateCamera=false;
    options.testCheckpoints=false;
    options.activePlayerCount=1;
    GameLayerFrameStep::run(options,cb);
    assert(order.front()==0 && order[1]==1 && order[2]==4);
    assert(order[11] == 14); // secondary-player controls copied even with one active player
    assert(order.back()==34);
    assert(std::find(order.begin(), order.end(), 22) == order.end());
    assert(std::find(order.begin(), order.end(), 26) == order.end());
    assert(std::find(order.begin(), order.end(), 27) == order.end());

    order.clear();
    options.suppressPlayerSimulationBranch=true;
    options.halfTick=false;
    options.updateSpawnObjects=true;
    options.updateRotations=true;
    options.savePositions=true;
    options.updatePortals=true;
    options.updateCollisionBlocks=true;
    options.processStateTriggers=true;
    options.updateCamera=true;
    options.testCheckpoints=true;
    GameLayerFrameStep::run(options,cb);
    assert((order == std::vector<int>{0,1,4,5,6,7,9,10,11,12,13,28,29,30,31,32,33,34,35}));

    order.clear();
    options.suppressPlayerSimulationBranch=false;
    options.halfTick=false;
    options.activePlayerCount=2;
    cb.shouldCheckPlayerCollisions=[](std::size_t player){return player==1;};
    GameLayerFrameStep::run(options,cb);
    assert(std::find(order.begin(), order.end(), 19) == order.end());
    assert(std::find(order.begin(), order.end(), 20) != order.end());
    assert(std::find(order.begin(), order.end(), 21) != order.end());
    assert(std::find(order.begin(), order.end(), 22) != order.end());
}
