#include "falkana/gameplay/collision_pipeline.hpp"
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
 return 0;
}
