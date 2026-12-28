#include "falkana/gameplay/play_layer_lifecycle.hpp"
namespace falkana::gameplay {
namespace {
template <class Callback> void invoke(const Callback& callback) { if (callback) callback(); }
}
PlayLayerInitResult PlayLayerLifecycle::initialize(const PlayLayerInitCallbacks& callbacks) {
 PlayLayerInitResult result;
 result.baseLayerAccepted=!callbacks.initializeBaseGameLayer||callbacks.initializeBaseGameLayer();
 if(!result.baseLayerAccepted) return result;
 invoke(callbacks.retainAndBindLevel); invoke(callbacks.initializeRunState);
 invoke(callbacks.resetActiveEnterEffects); invoke(callbacks.createLayerCollections);
 invoke(callbacks.setupGameLayers); invoke(callbacks.createParticleAndDebugNodes);
 invoke(callbacks.createPlayers); invoke(callbacks.decodeLevelPayload);
 result.levelIntegrityAccepted=!callbacks.verifyLevelIntegrity||callbacks.verifyLevelIntegrity();
 if(!result.levelIntegrityAccepted) invoke(callbacks.showLoadFailure);
 invoke(callbacks.prepareObjectCreation); result.objectCreationPrepared=true; return result;
}
bool PlayLayerLifecycle::drainObjectCreation(const PlayLayerObjectCreationCallbacks& callbacks,bool deferred) {
 if(!callbacks.progress) return false;
 if(!deferred) { if(!callbacks.processOneBatch) return false; while(callbacks.progress()<1.0F) callbacks.processOneBatch(); }
 return callbacks.progress()>=1.0F;
}
void PlayLayerLifecycle::finishObjectCreation(const PlayLayerFinishObjectCreationCallbacks& callbacks) {
 invoke(callbacks.sortAndAssignUserCoins); invoke(callbacks.createAndPlaceEndPortalIfRequired);
 invoke(callbacks.sortSpeedObjects); invoke(callbacks.orderSpawnObjects);
 invoke(callbacks.updateMaximumGameplayY); invoke(callbacks.releaseTemporaryObjectBatch);
 invoke(callbacks.advanceCreationHistory);
}
void PlayLayerLifecycle::completeSetup(const PlayLayerSetupCallbacks& callbacks) {
 invoke(callbacks.createTextLayers); invoke(callbacks.updateSpecialGroupData);
 invoke(callbacks.optimizeColorAndOpacityGroups); invoke(callbacks.scanDynamicAndActiveSaveObjects);
 invoke(callbacks.updateLayerAndBatchCapacity); invoke(callbacks.ensureLevelSettings);
 invoke(callbacks.synchronizeInitialEffectColors); invoke(callbacks.createBackgroundAndGroundLayers);
 invoke(callbacks.configurePlatformerAndGravityPresentation); invoke(callbacks.resetPlayer);
 invoke(callbacks.initializeMusicAndAudioEffects); invoke(callbacks.createAttemptAndInfoLabels);
 invoke(callbacks.updateCamera); invoke(callbacks.setupLevelStart);
 invoke(callbacks.createStartObjectAndCollisionBlock); invoke(callbacks.prepareMusicAndStartupAction);
 invoke(callbacks.scheduleGameUpdate); invoke(callbacks.checkSpawnObjectsAndApplyInitialEffects);
 invoke(callbacks.updateLevelColorsAndProximityEffects); invoke(callbacks.enforceHackedLevelExit);
}
PlayLayerResetResult PlayLayerLifecycle::finishReset(const PlayLayerResetCallbacks& callbacks) {
 PlayLayerResetResult result{};
 invoke(callbacks.sortSceneChildren);
 if(callbacks.sectionIndex) result.sortedSectionBuckets=callbacks.sectionIndex->sortAllSecondarySections();
 invoke(callbacks.continueResetAfterSectionSort);
 return result;
}
} // namespace falkana::gameplay
