#include "falkana/gameplay/collision_pipeline.hpp"
#include <cassert>
#include <vector>
using namespace falkana::gameplay;
int main() {
 GameObjectSectionIndex sections; const SectionCoordinate cell{4,9};
 assert(sections.add({30,cell,false,false,false}));
 assert(sections.add({10,cell,false,false,false}));
 assert(sections.add({20,cell,false,false,false}));
 std::vector<CollisionCandidate> candidates{
  {{{30,{{0,0},{5,5}},true,true}},8},
  {{{10,{{0,0},{5,5}},true,true}},8},
  {{{20,{{100,100},{110,110}},true,true}},8},
  {{{99,{{0,0},{5,5}},true,true}},8}};
 candidates[0].sectionObjectId=30; candidates[1].sectionObjectId=10;
 candidates[2].sectionObjectId=20; candidates[3].sectionObjectId=99;
 CollisionQuery query{{{0,0},{5,5}},{{2.5f,2.5f},{2.5f,2.5f},0},false};
 auto hits=CollisionCandidatePipeline::collectSection(query,sections,cell,SecondarySectionFamily::NonEffect,candidates,{});
 assert(hits.size()==2 && hits[0]->body.id==10 && hits[1]->body.id==30);
 // A candidate's physics/body key is not silently treated as its GameObject section ID.
 candidates[0].sectionObjectId.reset(); candidates[1].sectionObjectId.reset();
 hits=CollisionCandidatePipeline::collectSection(query,sections,cell,candidates,{});
 assert(hits.empty());
 candidates[0].sectionObjectId=30; candidates[1].sectionObjectId=10;
 assert(sections.remove(10));
 hits=CollisionCandidatePipeline::collectSection(query,sections,cell,candidates,{});
 assert(hits.size()==1 && hits[0]->body.id==30);
 return 0;
}
