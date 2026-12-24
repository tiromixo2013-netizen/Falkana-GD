#include "falkana/gameplay/player_object_collision.hpp"
#include <cassert>
using namespace falkana::gameplay;
int main() {
    PlayerObjectCollisionState state;
    state.position={5,4}; state.velocity={0,-8};
    PlayerObjectCollisionFrame f;
    f.previousPlayerBounds={{2,10},{8,16}};
    f.currentPlayerBounds={{2,4},{8,10}};
    f.previousObjectBounds={{0,0},{10,5}};
    f.currentObjectBounds=f.previousObjectBounds;
    f.playerVelocity={0,-8}; f.deltaSeconds=0.75f;
    int landed=0, moved=0;
    PlayerObjectCollisionCallbacks cb;
    cb.landed=[&](std::uint32_t id){assert(id==42);++landed;};
    cb.reposition=[&](Vec2){++moved;};
    auto r=PlayerObjectCollisionResolver::resolve(state,f,42,cb);
    assert(r.resolved && r.side==ContactSide::Bottom);
    assert(state.grounded && state.velocity.y==0 && state.lastGroundObjectId==42);
    assert(landed==1 && moved==1);

    PlayerObjectCollisionState head;
    head.position={5,8}; head.velocity={0,6};
    f.gravityDirection=-1;
    f.previousPlayerBounds={{2,-2},{8,4}};
    f.currentPlayerBounds={{2,4},{8,10}};
    f.previousObjectBounds={{0,8},{10,12}};
    f.currentObjectBounds=f.previousObjectBounds;
    f.playerVelocity={0,6}; f.deltaSeconds=0.5f;
    int headHits=0;
    cb.hitHead=[&](std::uint32_t){++headHits;};
    r=PlayerObjectCollisionResolver::resolve(head,f,43,cb);
    assert(r.resolved && r.side==ContactSide::Top && head.headContact && headHits==1);

    PlayerObjectCollisionState hazard;
    f.objectIsHazard=true;
    f.previousPlayerBounds=f.currentPlayerBounds={{2,9},{8,15}};
    f.previousObjectBounds=f.currentObjectBounds={{0,8},{10,16}};
    f.playerVelocity={0,0}; f.deltaSeconds=0.0f;
    int deaths=0; cb.triggerDeath=[&](){++deaths;};
    r=PlayerObjectCollisionResolver::resolve(hazard,f,44,cb);
    assert(r.hazardTriggered && hazard.dead && deaths==1);

    const std::vector<SlopeSupportCandidate> slopes{
        {51,{{0,0},{10,10}},{{0,0},{10,10}},true,true,false},
        {52,{{20,20},{30,30}},{{20,20},{30,30}},false,true,true}
    };
    auto slope=PlayerObjectCollisionResolver::probeSlopeSupport(
        {{2,2},{8,8}},{{2,2},{8,8}},slopes,
        [](std::uint32_t id,const Aabb&){ return id==51 ? 5.0f : 25.0f; });
    assert(slope.found && slope.objectId==51 && slope.floorTop && slope.slopeY==5.0f);

    PlayerObjectCollisionFrame invalid=f;
    invalid.gravityDirection=0.0f;
    r=PlayerObjectCollisionResolver::resolve(hazard,invalid,44,cb);
    assert(!r.resolved && !r.hazardTriggered);
}
