#pragma once

#include <functional>

namespace falkana::gameplay {

// Engine-neutral lifecycle orchestration recovered from GD 2.2081 PlayLayer.
// Callbacks own game data and Axmol-facing presentation; no Cocos ABI/types cross this boundary.
struct PlayLayerInitCallbacks {
    std::function<bool()> initializeBaseGameLayer;
    std::function<void()> retainAndBindLevel;
    std::function<void()> initializeRunState;
    std::function<void()> resetActiveEnterEffects;
    std::function<void()> createLayerCollections;
    std::function<void()> setupGameLayers;
    std::function<void()> createParticleAndDebugNodes;
    std::function<void()> createPlayers;
    std::function<void()> decodeLevelPayload;
    // Performs the original level-type-specific integrity decision.
    std::function<bool()> verifyLevelIntegrity;
    std::function<void()> showLoadFailure;
    std::function<void()> prepareObjectCreation;
};

struct PlayLayerObjectCreationCallbacks {
    std::function<float()> progress;
    std::function<void()> processOneBatch;
};

struct PlayLayerFinishObjectCreationCallbacks {
    std::function<void()> sortAndAssignUserCoins;
    std::function<void()> createAndPlaceEndPortalIfRequired;
    std::function<void()> sortSpeedObjects;
    std::function<void()> orderSpawnObjects;
    std::function<void()> updateMaximumGameplayY;
    std::function<void()> releaseTemporaryObjectBatch;
    std::function<void()> advanceCreationHistory;
};

struct PlayLayerSetupCallbacks {
    std::function<void()> createTextLayers;
    std::function<void()> updateSpecialGroupData;
    std::function<void()> optimizeColorAndOpacityGroups;
    std::function<void()> scanDynamicAndActiveSaveObjects;
    std::function<void()> updateLayerAndBatchCapacity;
    std::function<void()> ensureLevelSettings;
    std::function<void()> synchronizeInitialEffectColors;
    std::function<void()> createBackgroundAndGroundLayers;
    std::function<void()> configurePlatformerAndGravityPresentation;
    std::function<void()> resetPlayer;
    std::function<void()> initializeMusicAndAudioEffects;
    std::function<void()> createAttemptAndInfoLabels;
    std::function<void()> updateCamera;
    std::function<void()> setupLevelStart;
    std::function<void()> createStartObjectAndCollisionBlock;
    std::function<void()> prepareMusicAndStartupAction;
    std::function<void()> scheduleGameUpdate;
    std::function<void()> checkSpawnObjectsAndApplyInitialEffects;
    std::function<void()> updateLevelColorsAndProximityEffects;
    std::function<void()> enforceHackedLevelExit;
};

struct PlayLayerInitResult {
    bool baseLayerAccepted{};
    bool levelIntegrityAccepted{true};
    bool objectCreationPrepared{};
};

class PlayLayerLifecycle {
public:
    // Mirrors PlayLayer::init's high-level ordering. A failed base init exits immediately;
    // a failed level-integrity check displays the original load-failure state but does not
    // suppress the subsequent object-creation preparation.
    static PlayLayerInitResult initialize(const PlayLayerInitCallbacks& callbacks);

    // Mirrors init's synchronous drain: when deferred is false, process batches until the
    // original progress field reaches 1.0. No artificial batch cap changes game semantics.
    static bool drainObjectCreation(
        const PlayLayerObjectCreationCallbacks& callbacks, bool deferred);

    // Mirrors PlayLayer::createObjectsFromSetupFinished's semantic operation order.
    static void finishObjectCreation(
        const PlayLayerFinishObjectCreationCallbacks& callbacks);

    // Mirrors PlayLayer::setupHasCompleted's high-level sequence. Each callback is an
    // engine-neutral operation; Axmol implementation belongs in the integration layer.
    static void completeSetup(const PlayLayerSetupCallbacks& callbacks);
};

} // namespace falkana::gameplay
