#include "falkana/gameplay/collision_pipeline.hpp"
#include <cassert>
using namespace falkana::gameplay;
int main() {
    CollisionCandidate solid{{1,{{0,0},{10,10}},true,true},1};
    CollisionCandidate skipType{{2,{{0,0},{10,10}},true,true},7};
    CollisionCandidate defer{{3,{{0,0},{10,10}},true,true},0};
    CollisionQuery q{{{1,1},{2,2}},{{1.5f,1.5f},{1,1},0},false};
    int deferred=0;
    CollisionCallbacks cb;
    cb.queueDeferred=[&](const CollisionCandidate&){++deferred;};
    auto found=CollisionCandidatePipeline::collect(q,{solid,skipType,defer},cb);
    assert(found.size()==1 && found.front()->body.id==1 && deferred==1);
    GroundContactState state; state.verticalVelocity=-12;
    int eventId=0;
    GroundContactCallbacks callbacks;
    callbacks.playerIsFalling=[](float threshold){ return threshold<=-4.0f; };
    callbacks.gameEventTriggered=[&](int id,std::uint32_t objectId){ eventId=id; assert(objectId==1); };
    GroundContactSystem::hit(state,&solid,false,callbacks);
    assert(state.field9e4 && state.fieldA01 && state.field7c8 && state.fieldAac==2);
    assert(state.verticalVelocity==0 && state.lastGroundObjectId==1 && eventId==3);
}
