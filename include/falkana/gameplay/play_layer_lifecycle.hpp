#pragma once
#include <cstddef>
#include <functional>
#include "falkana/gameplay/game_object_section_index.hpp"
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
 std::function<bool()> verifyLevelIntegrity;
 std::function<void()> showLoadFailure;
 std::function<void()> prepareObjectCreation;
};
struct PlayLayerObjectCreationCallbacks { std::function<float()> progress; std::function<void()> processOneBatch; };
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
// resetLevel performs scene-child ordering immediately before GJBaseGameLayer::sortSectionVector.
// The section index is sorted at that exact lifecycle boundary, not during collision queries.
struct PlayLayerResetCallbacks {
 std::function<void()> sortSceneChildren;
 GameObjectSectionIndex* sectionIndex{};
 std::function<void()> continueResetAfterSectionSort;
};
struct PlayLayerResetResult { std::size_t sortedSectionBuckets{}; };
struct PlayLayerInitResult { bool baseLayerAccepted{}; bool levelIntegrityAccepted{true}; bool objectCreationPrepared{}; };
class PlayLayerLifecycle {
public:
 static PlayLayerInitResult initialize(const PlayLayerInitCallbacks&);
 static bool drainObjectCreation(const PlayLayerObjectCreationCallbacks&, bool deferred);
 static void finishObjectCreation(const PlayLayerFinishObjectCreationCallbacks&);
 static void completeSetup(const PlayLayerSetupCallbacks&);
 // Mirrors resetLevel's tail: qsortAllChildrenWithIndex, sortSectionVector, then
 // continue the reset tail. Global secondary lists remain insertion-ordered.
 [[nodiscard]] static PlayLayerResetResult finishReset(const PlayLayerResetCallbacks&);
};
} // namespace falkana::gameplay
