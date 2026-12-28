#include "falkana/gameplay/play_layer_lifecycle.hpp"
#include <cassert>
#include <vector>
using namespace falkana::gameplay;
int main() {
 {
  std::vector<int> order; PlayLayerInitCallbacks c;
  c.initializeBaseGameLayer=[&]{order.push_back(1);return true;};
  c.retainAndBindLevel=[&]{order.push_back(2);}; c.initializeRunState=[&]{order.push_back(3);};
  c.resetActiveEnterEffects=[&]{order.push_back(4);}; c.createLayerCollections=[&]{order.push_back(5);};
  c.setupGameLayers=[&]{order.push_back(6);}; c.createParticleAndDebugNodes=[&]{order.push_back(7);};
  c.createPlayers=[&]{order.push_back(8);}; c.decodeLevelPayload=[&]{order.push_back(9);};
  c.verifyLevelIntegrity=[&]{order.push_back(10);return false;}; c.showLoadFailure=[&]{order.push_back(11);};
  c.prepareObjectCreation=[&]{order.push_back(12);}; const auto r=PlayLayerLifecycle::initialize(c);
  assert(r.baseLayerAccepted&&!r.levelIntegrityAccepted&&r.objectCreationPrepared);
  assert((order==std::vector<int>{1,2,3,4,5,6,7,8,9,10,11,12}));
 }
 {
  int batches=0; float progress=0; PlayLayerObjectCreationCallbacks c;
  c.progress=[&]{return progress;}; c.processOneBatch=[&]{++batches;progress=batches==3?1.0F:progress+0.25F;};
  assert(PlayLayerLifecycle::drainObjectCreation(c,false)&&batches==3);
  assert(PlayLayerLifecycle::drainObjectCreation(c,true));
 }
 {
  std::vector<int> order; PlayLayerFinishObjectCreationCallbacks c;
  c.sortAndAssignUserCoins=[&]{order.push_back(1);}; c.createAndPlaceEndPortalIfRequired=[&]{order.push_back(2);};
  c.sortSpeedObjects=[&]{order.push_back(3);}; c.orderSpawnObjects=[&]{order.push_back(4);};
  c.updateMaximumGameplayY=[&]{order.push_back(5);}; c.releaseTemporaryObjectBatch=[&]{order.push_back(6);};
  c.advanceCreationHistory=[&]{order.push_back(7);}; PlayLayerLifecycle::finishObjectCreation(c);
  assert((order==std::vector<int>{1,2,3,4,5,6,7}));
 }
 {
  std::vector<int> order; PlayLayerSetupCallbacks c;
  c.createTextLayers=[&]{order.push_back(1);}; c.updateSpecialGroupData=[&]{order.push_back(2);};
  c.optimizeColorAndOpacityGroups=[&]{order.push_back(3);}; c.scanDynamicAndActiveSaveObjects=[&]{order.push_back(4);};
  c.updateLayerAndBatchCapacity=[&]{order.push_back(5);}; c.ensureLevelSettings=[&]{order.push_back(6);};
  c.synchronizeInitialEffectColors=[&]{order.push_back(7);}; c.createBackgroundAndGroundLayers=[&]{order.push_back(8);};
  c.configurePlatformerAndGravityPresentation=[&]{order.push_back(9);}; c.resetPlayer=[&]{order.push_back(10);};
  c.initializeMusicAndAudioEffects=[&]{order.push_back(11);}; c.createAttemptAndInfoLabels=[&]{order.push_back(12);};
  c.updateCamera=[&]{order.push_back(13);}; c.setupLevelStart=[&]{order.push_back(14);};
  c.createStartObjectAndCollisionBlock=[&]{order.push_back(15);}; c.prepareMusicAndStartupAction=[&]{order.push_back(16);};
  c.scheduleGameUpdate=[&]{order.push_back(17);}; c.checkSpawnObjectsAndApplyInitialEffects=[&]{order.push_back(18);};
  c.updateLevelColorsAndProximityEffects=[&]{order.push_back(19);}; c.enforceHackedLevelExit=[&]{order.push_back(20);};
  PlayLayerLifecycle::completeSetup(c); assert(order.size()==20);
  for(int i=0;i<20;++i) assert(order[static_cast<std::size_t>(i)]==i+1);
 }
 {
  GameObjectSectionIndex index; const SectionCoordinate cell{2,7};
  assert(index.add({40,cell,true,false,false})); assert(index.add({10,cell,true,false,false}));
  assert(index.add({30,cell,false,false,false})); assert(index.add({20,cell,false,false,false}));
  assert(index.add({99,cell,true,false,true}));
  std::vector<int> order; PlayLayerResetCallbacks c; c.sectionIndex=&index;
  c.sortSceneChildren=[&]{order.push_back(1);}; c.continueResetAfterSectionSort=[&]{order.push_back(3);};
  const auto result=PlayLayerLifecycle::finishReset(c);
  order.insert(order.begin()+1,2);
  assert((order==std::vector<int>{1,2,3}));
  assert(result.sortedSectionBuckets==2);
  assert(index.collisionBlocks(cell)[0]==10&&index.collisionBlocks(cell)[1]==40);
  assert(index.nonEffect(cell)[0]==20&&index.nonEffect(cell)[1]==30);
  assert(index.globalCollisionBlocks().size()==1&&index.globalCollisionBlocks()[0]==99);
 }
 {
  int later=0; PlayLayerInitCallbacks c; c.initializeBaseGameLayer=[] {return false;};
  c.retainAndBindLevel=[&]{++later;}; const auto r=PlayLayerLifecycle::initialize(c);
  assert(!r.baseLayerAccepted&&!r.objectCreationPrepared&&later==0);
 }
}
