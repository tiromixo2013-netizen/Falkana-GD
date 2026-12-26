#include "falkana/gameplay/collision_pipeline.hpp"
#include <cassert>
using namespace falkana::gameplay;
int main() {
    CollisionCandidate solid{{1,{{0,0},{10,10}},true,true},1};
    solid.groundEventId = 42; // GameObject +0x3E6; body.id is the separate +0x384 key.
    CollisionCandidate skipType{{2,{{0,0},{10,10}},true,true},7};
    CollisionCandidate defer{{3,{{0,0},{10,10}},true,true},0};
    defer.gameObjectPointer = 0x11110000U;
    CollisionCandidate special{{4,{{100,100},{110,110}},true,true},0x19};
    special.specialRectType19=true;
    special.gameObjectPointer = 0x22220000U;
    CollisionQuery q{{{1,1},{2,2}},{{1.5f,1.5f},{1,1},0},false};
    int deferred=0, specialRectCalls=0, ordinaryRectCalls=0;
    std::uintptr_t deferredPointer=0;
    CollisionCallbacks cb;
    cb.queueDeferred=[&](const CollisionCandidate& candidate){++deferred; deferredPointer=candidate.gameObjectPointer;};
    cb.collisionBounds=[&](const CollisionCandidate& candidate) {
        if(candidate.specialRectType19) {
            ++specialRectCalls;
            return Aabb{{0,0},{3,3}};
        }
        ++ordinaryRectCalls;
        return candidate.body.bounds;
    };
    const std::vector<CollisionCandidate> candidates{solid,skipType,defer,special};
    auto found=CollisionCandidatePipeline::collect(q,candidates,cb);
    assert(found.size()==2);
    assert(found[0]->body.id==1);
    assert(found[1]->body.id==4);
    assert(deferred==1 && specialRectCalls==1 && ordinaryRectCalls==0);
    assert(deferredPointer==0x11110000U);
    assert(found[1]->gameObjectPointer==0x22220000U);

    CollisionCandidate later{{5,{{0,0},{10,10}},true,true},1};
    CollisionCandidate earlier{{6,{{0,0},{10,10}},true,true},1};
    std::vector<int> order;
    CollisionImmediatePassCallbacks pass;
    pass.resolve=[&](const CollisionCandidate& candidate) {
        order.push_back(static_cast<int>(candidate.body.id));
    };
    pass.refreshPlayerBounds=[&](CollisionQuery&) { order.push_back(-1); };
    auto passResult=CollisionImmediatePass::run(q,{later,earlier},cb,pass);
    assert(passResult.collected==2 && passResult.resolved==2);
    assert((order==std::vector<int>{6,-1,5,-1}));

    GroundContactState state; state.verticalVelocity=-12;
    int eventId=0;
    GroundContactCallbacks callbacks;
    callbacks.playerIsFalling=[](float threshold){ return threshold == -4.0f; };
    callbacks.gameEventTriggered=[&](int id,std::uint32_t objectId){ eventId=id; assert(objectId==42); };
    GroundContactSystem::hit(state,&solid,false,callbacks);
    assert(state.field9e4 && state.fieldA01 && state.field7c8 && state.fieldAac==2);
    assert(state.verticalVelocity==0 && state.lastGroundEventId==42 && eventId==3);

    GroundContactState boundaryState;
    boundaryState.verticalVelocity = -6.0f;
    std::uint32_t boundaryObjectId = 99;
    callbacks.playerIsFalling = [](float threshold) { return threshold == -8.0f; };
    callbacks.gameEventTriggered = [&](int id, std::uint32_t objectId) {
        eventId = id;
        boundaryObjectId = objectId;
    };
    GroundContactSystem::hitBoundary(boundaryState, true, callbacks);
    assert(boundaryState.verticalVelocity == 0.0f);
    assert(!boundaryState.hasGroundObject && boundaryState.lastGroundEventId == 0);
    assert(boundaryState.field9e4 && !boundaryState.fieldA01);
    assert(boundaryState.field7c8 && boundaryState.fieldAac == 2);
    assert(boundaryObjectId == 0 && eventId == 4);

    CollisionCandidate signedEvent = solid;
    signedEvent.groundEventId = -7;
    GroundContactState signedState;
    GroundContactSystem::hit(signedState, &signedEvent, true);
    assert(signedState.lastGroundEventId == -7);
}
