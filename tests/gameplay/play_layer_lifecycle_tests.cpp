#include "falkana/gameplay/play_layer_lifecycle.hpp"

#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    {
        std::vector<int> order;
        PlayLayerInitCallbacks callbacks;
        callbacks.initializeBaseGameLayer = [&] { order.push_back(1); return true; };
        callbacks.retainAndBindLevel = [&] { order.push_back(2); };
        callbacks.initializeRunState = [&] { order.push_back(3); };
        callbacks.resetActiveEnterEffects = [&] { order.push_back(4); };
        callbacks.createLayerCollections = [&] { order.push_back(5); };
        callbacks.setupGameLayers = [&] { order.push_back(6); };
        callbacks.createParticleAndDebugNodes = [&] { order.push_back(7); };
        callbacks.createPlayers = [&] { order.push_back(8); };
        callbacks.decodeLevelPayload = [&] { order.push_back(9); };
        callbacks.verifyLevelIntegrity = [&] { order.push_back(10); return false; };
        callbacks.showLoadFailure = [&] { order.push_back(11); };
        callbacks.prepareObjectCreation = [&] { order.push_back(12); };
        const auto result = PlayLayerLifecycle::initialize(callbacks);
        assert(result.baseLayerAccepted);
        assert(!result.levelIntegrityAccepted);
        assert(result.objectCreationPrepared);
        assert((order == std::vector<int>{1,2,3,4,5,6,7,8,9,10,11,12}));
    }

    {
        int batches = 0;
        float progress = 0.0F;
        PlayLayerObjectCreationCallbacks callbacks;
        callbacks.progress = [&] { return progress; };
        callbacks.processOneBatch = [&] {
            ++batches;
            progress = batches == 3 ? 1.0F : progress + 0.25F;
        };
        assert(PlayLayerLifecycle::drainObjectCreation(callbacks, false));
        assert(batches == 3);
        assert(PlayLayerLifecycle::drainObjectCreation(callbacks, true));
    }

    {
        std::vector<int> order;
        PlayLayerFinishObjectCreationCallbacks callbacks;
        callbacks.sortAndAssignUserCoins = [&] { order.push_back(1); };
        callbacks.createAndPlaceEndPortalIfRequired = [&] { order.push_back(2); };
        callbacks.sortSpeedObjects = [&] { order.push_back(3); };
        callbacks.orderSpawnObjects = [&] { order.push_back(4); };
        callbacks.updateMaximumGameplayY = [&] { order.push_back(5); };
        callbacks.releaseTemporaryObjectBatch = [&] { order.push_back(6); };
        callbacks.advanceCreationHistory = [&] { order.push_back(7); };
        PlayLayerLifecycle::finishObjectCreation(callbacks);
        assert((order == std::vector<int>{1,2,3,4,5,6,7}));
    }

    {
        std::vector<int> order;
        PlayLayerSetupCallbacks callbacks;
        callbacks.createTextLayers = [&] { order.push_back(1); };
        callbacks.updateSpecialGroupData = [&] { order.push_back(2); };
        callbacks.optimizeColorAndOpacityGroups = [&] { order.push_back(3); };
        callbacks.scanDynamicAndActiveSaveObjects = [&] { order.push_back(4); };
        callbacks.updateLayerAndBatchCapacity = [&] { order.push_back(5); };
        callbacks.ensureLevelSettings = [&] { order.push_back(6); };
        callbacks.synchronizeInitialEffectColors = [&] { order.push_back(7); };
        callbacks.createBackgroundAndGroundLayers = [&] { order.push_back(8); };
        callbacks.configurePlatformerAndGravityPresentation = [&] { order.push_back(9); };
        callbacks.resetPlayer = [&] { order.push_back(10); };
        callbacks.initializeMusicAndAudioEffects = [&] { order.push_back(11); };
        callbacks.createAttemptAndInfoLabels = [&] { order.push_back(12); };
        callbacks.updateCamera = [&] { order.push_back(13); };
        callbacks.setupLevelStart = [&] { order.push_back(14); };
        callbacks.createStartObjectAndCollisionBlock = [&] { order.push_back(15); };
        callbacks.prepareMusicAndStartupAction = [&] { order.push_back(16); };
        callbacks.scheduleGameUpdate = [&] { order.push_back(17); };
        callbacks.checkSpawnObjectsAndApplyInitialEffects = [&] { order.push_back(18); };
        callbacks.updateLevelColorsAndProximityEffects = [&] { order.push_back(19); };
        callbacks.enforceHackedLevelExit = [&] { order.push_back(20); };
        PlayLayerLifecycle::completeSetup(callbacks);
        assert(order.size() == 20);
        for (int i = 0; i < 20; ++i) assert(order[static_cast<std::size_t>(i)] == i + 1);
    }

    {
        int laterStages = 0;
        PlayLayerInitCallbacks callbacks;
        callbacks.initializeBaseGameLayer = [] { return false; };
        callbacks.retainAndBindLevel = [&] { ++laterStages; };
        const auto result = PlayLayerLifecycle::initialize(callbacks);
        assert(!result.baseLayerAccepted);
        assert(!result.objectCreationPrepared);
        assert(laterStages == 0);
    }
}
