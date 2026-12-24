#include "falkana/gameplay/collision_pipeline.hpp"
#include <cassert>
using namespace falkana::gameplay;
int main() {
    CollisionCandidate solid{{1,{{0,0},{10,10}},true,true},1};
    CollisionCandidate skipType{{2,{{0,0},{10,10}},true,true},7};
    CollisionCandidate defer{{3,{{0,0},{10,10}},true,true},0};
    CollisionCandidate special{{4,{{100,100},{110,110}},true,true},0x19};
    special.specialRectType19=true;
    CollisionQuery q{{{1,1},{2,2}},{{1.5f,1.5f},{1,1},0},false};
    int deferred=0, specialRectCalls=0, ordinaryRectCalls=0;
    CollisionCallbacks cb;
    cb.queueDeferred=[&](const CollisionCandidate&){++deferred;};
    cb.collisionBounds=[&](const CollisionCandidate& candidate) {
        if(candidate.specialRectType19) {
            ++specialRectCalls;
            return Aabb{{0,0},{3,3}};
        }
        ++ordinaryRectCalls;
        return candidate.body.bounds;
    };
    auto found=CollisionCandidatePipeline::collect(q,{solid,skipType,defer,special},cb);
    assert(found.size()==2 && found[0]->body.id==1 && found[1]->body.id==4);
    assert(deferred==1 && specialRectCalls==1 && ordinaryRectCalls==0);

    GroundContactState state; state.verticalVelocity=-12;
    int eventId=0;
    GroundContactCallbacks callbacks;
    callbacks.playerIsFalling=[](float threshold){ return threshold<=-4.0f; };
    callbacks.gameEventTriggered=[&](int id,std::uint32_t objectId){ eventId=id; assert(objectId==1); };
    GroundContactSystem::hit(state,&solid,false,callbacks);
    assert(state.field9e4 && state.fieldA01 && state.field7c8 && state.fieldAac==2);
    assert(state.verticalVelocity==0 && state.lastGroundObjectId==1 && eventId==3);
}
