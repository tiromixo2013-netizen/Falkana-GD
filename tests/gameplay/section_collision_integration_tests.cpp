#include "falkana/gameplay/collision_pipeline.hpp"
#include "falkana/runtime/worker_pool.hpp"
#include <cassert>
#include <vector>
using namespace falkana::gameplay;
int main() {
 GameObjectSectionIndex sections;
 const SectionCoordinate cell{4,9};
 assert(sections.add({30,cell,false,false,false}));
 assert(sections.add({10,cell,false,false,false}));
 assert(sections.add({20,cell,false,false,false}));
 const auto makeCandidate=[](std::uint32_t id,Aabb bounds) {
  CollisionCandidate c{}; c.body=CollisionBody{id,bounds,true,true}; c.objectType=8; c.sectionObjectId=id; return c;
 };
 std::vector<CollisionCandidate> candidates{
  makeCandidate(30,{{0,0},{5,5}}),makeCandidate(10,{{0,0},{5,5}}),
  makeCandidate(20,{{100,100},{110,110}}),makeCandidate(99,{{0,0},{5,5}})
 };
 CollisionQuery query{{{0,0},{5,5}},{{2.5f,2.5f},{2.5f,2.5f},0},false};
 auto hits=CollisionCandidatePipeline::collectSection(query,sections,cell,SecondarySectionFamily::NonEffect,candidates,{});
 assert(hits.size()==2&&hits[0]->body.id==10&&hits[1]->body.id==30);
 candidates[0].sectionObjectId.reset(); candidates[1].sectionObjectId.reset();
 hits=CollisionCandidatePipeline::collectSection(query,sections,cell,SecondarySectionFamily::NonEffect,candidates,{});
 assert(hits.empty());
 candidates[0].sectionObjectId=30; candidates[1].sectionObjectId=10;
 assert(sections.remove(10));
 hits=CollisionCandidatePipeline::collectSection(query,sections,cell,SecondarySectionFamily::NonEffect,candidates,{});
 assert(hits.size()==1&&hits[0]->body.id==30);
 GameObjectSectionIndex globalSections;
 assert(globalSections.add({40,cell,true,false,true})); assert(globalSections.add({15,cell,true,false,true}));
 std::vector<CollisionCandidate> globalCandidates{makeCandidate(15,{{0,0},{5,5}}),makeCandidate(40,{{0,0},{5,5}})};
 auto globalHits=CollisionCandidatePipeline::collectGlobalSecondary(query,globalSections,SecondarySectionFamily::CollisionBlock,globalCandidates,{});
 assert(globalHits.size()==2&&globalHits[0]->sectionObjectId==40&&globalHits[1]->sectionObjectId==15);
 // Reset-level sort must sort both per-section families and repair each object's
 // +0x270 secondary ordinal; it must not touch global vectors.
 GameObjectSectionIndex resetIndex;
 assert(resetIndex.add({30,cell,true,false,false}));
 assert(resetIndex.add({10,cell,true,false,false}));
 assert(resetIndex.add({50,cell,false,false,false}));
 assert(resetIndex.add({20,cell,false,false,false}));
 assert(resetIndex.add({90,cell,true,false,true}));
 assert(resetIndex.sortAllSecondarySections()==2);
 const auto& sortedBlocks=resetIndex.collisionBlocks(cell);
 const auto& sortedNonEffect=resetIndex.nonEffect(cell);
 assert(sortedBlocks.size()==2&&sortedBlocks[0]==10&&sortedBlocks[1]==30);
 assert(sortedNonEffect.size()==2&&sortedNonEffect[0]==20&&sortedNonEffect[1]==50);
 assert(resetIndex.membership(10)->secondaryOrdinal==0);
 assert(resetIndex.membership(30)->secondaryOrdinal==1);
 assert(resetIndex.membership(20)->secondaryOrdinal==0);
 assert(resetIndex.membership(50)->secondaryOrdinal==1);
 assert(!resetIndex.isNonEffectSectionDirty(cell));
 assert(resetIndex.globalCollisionBlocks().size()==1&&resetIndex.globalCollisionBlocks()[0]==90);
 // Query-time collision-block collection still preserves the reset-established order.
 std::vector<CollisionCandidate> resetCandidates{
  makeCandidate(30,{{0,0},{5,5}}),makeCandidate(10,{{0,0},{5,5}})
 };
 auto resetHits=CollisionCandidatePipeline::collectSection(query,resetIndex,cell,SecondarySectionFamily::CollisionBlock,resetCandidates,{});
 assert(resetHits.size()==2&&resetHits[0]->sectionObjectId==10&&resetHits[1]->sectionObjectId==30);

 // updateCollisionBlocks traversal: caller-provided section order is retained,
 // then the independent global collision-block vector is visited last.
 GameObjectSectionIndex traversalIndex;
 const SectionCoordinate firstCell{2,3}, secondCell{2,4};
 assert(traversalIndex.add({31,firstCell,true,false,false}));
 assert(traversalIndex.add({11,firstCell,true,false,false}));
 assert(traversalIndex.add({42,secondCell,true,false,false}));
 assert(traversalIndex.add({22,secondCell,true,false,false}));
 assert(traversalIndex.add({99,firstCell,true,false,true}));
 assert(traversalIndex.sortAllSecondarySections()==2);
 std::vector<CollisionCandidate> traversalCandidates{
  makeCandidate(11,{{0,0},{5,5}}),makeCandidate(31,{{0,0},{5,5}}),
  makeCandidate(22,{{0,0},{5,5}}),makeCandidate(42,{{0,0},{5,5}}),
  makeCandidate(99,{{0,0},{5,5}})
 };
 auto traversalHits=CollisionCandidatePipeline::collectCollisionBlocks(
  query,traversalIndex,{secondCell,firstCell},traversalCandidates,{});
 assert(traversalHits.size()==5);
 assert(traversalHits[0]->sectionObjectId==22);
 assert(traversalHits[1]->sectionObjectId==42);
 assert(traversalHits[2]->sectionObjectId==11);
 assert(traversalHits[3]->sectionObjectId==31);
 assert(traversalHits[4]->sectionObjectId==99);

 // Recovered checkCollisionBlocks narrowphase: self/disabled skips, inclusive
 // AABB edge contact, bidirectional OBB tests, and ordered +0x680 callback keys.
 auto makeBlock=[&makeCandidate](std::uint32_t uniqueId,std::uint32_t key,Aabb bounds,bool disabled=false,bool rotated=false) {
  auto c=makeCandidate(uniqueId,bounds); c.collisionBlockKey=key;
  c.excludedFlag28a=disabled; c.rotatedCollisionFlag=rotated;
  c.orientedBounds=Obb{{(bounds.min.x+bounds.max.x)*0.5f,(bounds.min.y+bounds.max.y)*0.5f},
                       {(bounds.max.x-bounds.min.x)*0.5f,(bounds.max.y-bounds.min.y)*0.5f},0.0f};
  return c;
 };
 auto target=makeBlock(500,700,{{0,0},{10,10}});
 std::vector<CollisionCandidate> narrowCandidates{
  makeBlock(500,701,{{0,0},{10,10}}),
  makeBlock(501,702,{{10,4},{12,6}},true),
  makeBlock(502,703,{{10,4},{12,6}}),
  makeBlock(503,704,{{2,2},{4,4}},false,true),
  makeBlock(504,705,{{30,30},{40,40}})
 };
 std::vector<std::pair<std::uint32_t,std::uint32_t>> blockCallbacks;
 int oneWayCalls=0;
 CollisionBlockNarrowphaseCallbacks narrowCallbacks;
 narrowCallbacks.overlaps1Way=[&](const Obb&,const Obb&) { ++oneWayCalls; return true; };
 narrowCallbacks.onCollisionBlock=[&](std::uint32_t a,std::uint32_t b) { blockCallbacks.emplace_back(a,b); };
 assert(CollisionBlockNarrowphase::run(target,narrowCandidates,narrowCallbacks)==2);
 assert(blockCallbacks.size()==2&&blockCallbacks[0]==std::make_pair(700U,703U));
 assert(blockCallbacks[1]==std::make_pair(700U,704U));
 assert(oneWayCalls==2);
 narrowCallbacks.overlaps1Way=[](const Obb&,const Obb&) { return false; };
 blockCallbacks.clear();
 assert(CollisionBlockNarrowphase::run(target,narrowCandidates,narrowCallbacks)==1);
 assert(blockCallbacks[0]==std::make_pair(700U,703U));

 // Recovered +0x27C != 0 rectangle scan. Binary caps each rect coordinate
 // at 1e7, applies the layer scale, pads by one section, truncates toward zero,
 // and clamps each outer row's middle upper bound to its real bucket count.
 const auto rectanglePlan=planRectangleCollisionBlockSections(
  {{10.0f,20.0f},{30.0f,50.0f}},0.1f,0.1f,8,{8,8,8,8,8,8,8,8});
 assert(rectanglePlan.size()==30);
 assert((rectanglePlan.front()==SectionCoordinate{0,1}));
 assert((rectanglePlan.back()==SectionCoordinate{4,6}));
 const auto cappedPlan=planRectangleCollisionBlockSections(
  {{20'000'000.0f,0.0f},{30'000'000.0f,20.0f}},0.001f,0.1f,20,{20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20});
 assert(!cappedPlan.empty());
 assert(cappedPlan.front().outer==9999);
 assert(planRectangleCollisionBlockSections(
  {{-10.0f,-10.0f},{-1.0f,-1.0f}},1.0f,1.0f,4,{4,4,4,4}).size()==4);
 assert(planRectangleCollisionBlockSections(
  {{0.0f,0.0f},{10.0f,10.0f}},1.0f,1.0f,0,{}).empty());

 // Recovered +0x27C == 0 updateCollisionBlocks region scan: outer-major,
 // middle ascending, with the upper middle bound clamped per outer bucket.
 const auto planned=planNearbyCollisionBlockSections({2,3},4,{5,4,3,2});
 assert((planned==std::vector<SectionCoordinate>{{1,2},{1,3},{2,2}}));
 assert(planNearbyCollisionBlockSections({0,0},2,{1,2}).size()==2);
 assert(planNearbyCollisionBlockSections({8,0},2,{1,2}).empty());
 assert(planNearbyCollisionBlockSections({-1,0},2,{1,2}).empty());


 // Full rectangle/nearby bucket orchestration resolves IDs against a stable
 // snapshot, preserves each source vector order, skips stale IDs, and scans
 // global collision blocks after all local sections.
 GameObjectSectionIndex scanIndex;
 assert(scanIndex.add({31,firstCell,true,false,false}));
 assert(scanIndex.add({11,firstCell,true,false,false}));
 assert(scanIndex.add({42,secondCell,true,false,false}));
 assert(scanIndex.add({22,secondCell,true,false,false}));
 assert(scanIndex.add({99,firstCell,true,false,true}));
 assert(scanIndex.add({77,{2,5},true,false,false})); // stale snapshot entry
 assert(scanIndex.sortAllSecondarySections()==3);
 auto scanTarget=makeBlock(500,700,{{0,0},{5,5}});
 std::vector<CollisionCandidate> scanSnapshot{
  makeBlock(42,704,{{0,0},{5,5}}), makeBlock(11,701,{{0,0},{5,5}}),
  makeBlock(99,799,{{0,0},{5,5}}), makeBlock(22,702,{{0,0},{5,5}}),
  makeBlock(31,703,{{0,0},{5,5}})
 };
 std::vector<std::uint32_t> scanCallbackOrder;
 CollisionBlockNarrowphaseCallbacks scanCallbacks;
 scanCallbacks.onCollisionBlock=[&](std::uint32_t, std::uint32_t candidateKey) {
  scanCallbackOrder.push_back(candidateKey);
 };
 const auto scanResult=CollisionBlockSectionScan::run(
  scanTarget,scanIndex,{secondCell,firstCell,{2,5}},scanSnapshot,scanCallbacks);
 assert(scanResult.sectionsVisited==3&&scanResult.bucketsVisited==4);
 assert(scanResult.candidatesResolved==5&&scanResult.callbacksInvoked==5);
 assert((scanCallbackOrder==std::vector<std::uint32_t>{702,704,701,703,799}));


 // Production entry points derive the section traversal from recovered
 // rectangle/nearby rules before executing the same ordered bucket scan.
 std::vector<std::uint32_t> rectangleOrder;
 auto rectangleCallbacks=scanCallbacks;
 rectangleCallbacks.onCollisionBlock=[&](std::uint32_t, std::uint32_t key) {
  rectangleOrder.push_back(key);
 };
 const auto rectangleScan=CollisionBlockSectionScan::runRectangle(
  scanTarget,scanIndex,{{2,3},{2,4}},1.0f,1.0f,4,
  {10,10,10,10},scanSnapshot,rectangleCallbacks);
 assert(rectangleScan.callbacksInvoked==5);
 assert((rectangleOrder==std::vector<std::uint32_t>{701,703,702,704,799}));
 std::vector<std::uint32_t> nearbyOrder;
 auto nearbyCallbacks=scanCallbacks;
 nearbyCallbacks.onCollisionBlock=[&](std::uint32_t, std::uint32_t key) {
  nearbyOrder.push_back(key);
 };
 const auto nearbyScan=CollisionBlockSectionScan::runNearby(
  scanTarget,scanIndex,{2,3},4,{10,10,10,10},scanSnapshot,nearbyCallbacks);
 assert(nearbyScan.callbacksInvoked==5);
 assert((nearbyOrder==std::vector<std::uint32_t>{701,703,702,704,799}));


 // Independent AABB broad-phase work is parallelized over immutable candidates;
 // final OBB checks and stateful callbacks remain serial in original order.
 std::vector<CollisionCandidate> parallelCandidates;
 parallelCandidates.reserve(512);
 for (std::uint32_t i=0;i<512;++i)
  parallelCandidates.push_back(makeBlock(1000U+i,2000U+i,{{0,0},{5,5}}));
 falkana::runtime::WorkerPool::Options poolOptions;
 poolOptions.maxWorkerThreads=2;
 poolOptions.reserveOneCoreForSystem=false;
 falkana::runtime::WorkerPool collisionWorkers(poolOptions);
 std::vector<std::uint32_t> serialKeys,parallelKeys;
 CollisionBlockNarrowphaseCallbacks serialCallbacks;
 serialCallbacks.onCollisionBlock=[&](std::uint32_t,std::uint32_t key){serialKeys.push_back(key);};
 CollisionBlockNarrowphaseCallbacks parallelCallbacks;
 parallelCallbacks.onCollisionBlock=[&](std::uint32_t,std::uint32_t key){parallelKeys.push_back(key);};
 const auto serialCount=CollisionBlockNarrowphase::run(
  scanTarget,parallelCandidates,serialCallbacks);
 const auto parallelCount=CollisionBlockNarrowphase::run(
  scanTarget,parallelCandidates,parallelCallbacks,&collisionWorkers,1U);
 assert(serialCount==512&&parallelCount==serialCount);
 assert(serialKeys==parallelKeys);

 return 0;
}
