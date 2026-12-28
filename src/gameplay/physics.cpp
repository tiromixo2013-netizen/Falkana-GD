#include "falkana/gameplay/physics.hpp"
#include <array>
#include <utility>

namespace falkana::gameplay {
namespace {
constexpr float kEpsilon=1.0e-5f;
Vec2 rotate(Vec2 p,float a) noexcept { const float c=std::cos(a),s=std::sin(a); return {p.x*c-p.y*s,p.x*s+p.y*c}; }
std::array<Vec2,2> axes(const Obb& b) noexcept { return {rotate({1,0},b.rotationRadians),rotate({0,1},b.rotationRadians)}; }
bool separated(const Obb& a,const Obb& b,Vec2 axis) noexcept {
    const auto aa=axes(a),bb=axes(b);
    const float ra=a.halfExtent.x*std::abs(axis.x*aa[0].x+axis.y*aa[0].y)+a.halfExtent.y*std::abs(axis.x*aa[1].x+axis.y*aa[1].y);
    const float rb=b.halfExtent.x*std::abs(axis.x*bb[0].x+axis.y*bb[0].y)+b.halfExtent.y*std::abs(axis.x*bb[1].x+axis.y*bb[1].y);
    const Vec2 d=b.center-a.center;
    return std::abs(d.x*axis.x+d.y*axis.y)>ra+rb;
}
}
bool Aabb::valid() const noexcept { return min.x<=max.x&&min.y<=max.y; }
bool Aabb::overlaps(const Aabb& b) const noexcept {
    return valid()&&b.valid()&&min.x<=b.max.x&&max.x>=b.min.x&&min.y<=b.max.y&&max.y>=b.min.y;
}
bool Obb::overlaps(const Obb& b) const noexcept {
    const auto aAxes=axes(*this),bAxes=axes(b);
    for(Vec2 axis:{aAxes[0],aAxes[1],bAxes[0],bAxes[1]}) if(separated(*this,b,axis)) return false;
    return true;
}
Aabb Obb::bounds() const noexcept {
    const auto basis=axes(*this);
    const float ex=std::abs(basis[0].x)*halfExtent.x+std::abs(basis[1].x)*halfExtent.y;
    const float ey=std::abs(basis[0].y)*halfExtent.x+std::abs(basis[1].y)*halfExtent.y;
    return {{center.x-ex,center.y-ey},{center.x+ex,center.y+ey}};
}
PlayerMotionSystem::PlayerMotionSystem(MotionTuning t):tuning_(t){}
void PlayerMotionSystem::setJumpUpdate(JumpUpdate cb){jumpUpdate_=std::move(cb);}
void PlayerMotionSystem::setMoveUpdate(MoveUpdate cb){moveUpdate_=std::move(cb);}
void PlayerMotionSystem::update(PlayerState& p,float frameDelta) const {
    if(!p.active||!std::isfinite(frameDelta)||frameDelta<=0) return;
    const float safeDelta=std::min(frameDelta,std::max(tuning_.maxDeltaSeconds,kEpsilon));
    const float maxStep=std::max(tuning_.maxSubstepSeconds,kEpsilon);
    const int steps=std::max(1,static_cast<int>(std::ceil(safeDelta/maxStep)));
    const float dt=safeDelta/static_cast<float>(steps);
    p.previousPosition=p.position; p.frameDisplacement={};
    p.grounded=p.ceilingContact=p.leftContact=p.rightContact=false;
    for(int i=0;i<steps;++i) integrateSubstep(p,dt);
    p.frameDisplacement=p.position-p.previousPosition;
}
void PlayerMotionSystem::integrateSubstep(PlayerState& p,float dt) const {
    const float scaledDt=dt*std::max(0.0f,p.timeScale);
    if(scaledDt<=0) return;
    if(jumpUpdate_) jumpUpdate_(p,scaledDt);
    if(p.gravityEnabled&&!p.grounded) {
        p.velocity.y+=tuning_.gravityAcceleration*p.verticalAccelerationScale*p.gravityDirection*scaledDt;
        p.velocity.y=std::clamp(p.velocity.y,-tuning_.maxVerticalSpeed,tuning_.maxVerticalSpeed);
    }
    if(p.mode==PlayerMode::Platformer&&moveUpdate_) moveUpdate_(p,scaledDt);
    else p.position.x+=tuning_.horizontalSpeed*p.horizontalSpeedScale*scaledDt;
    p.position.y+=p.velocity.y*scaledDt;
}
std::optional<Contact> CollisionSystem::detectAabb(const Aabb& p,const CollisionBody& b) noexcept {
    if(!b.enabled||!b.solid||!p.overlaps(b.bounds)) return std::nullopt;
    const float fromLeft=p.max.x-b.bounds.min.x,fromRight=b.bounds.max.x-p.min.x;
    const float fromBelow=p.max.y-b.bounds.min.y,fromAbove=b.bounds.max.y-p.min.y;
    const float depth=std::min({fromLeft,fromRight,fromBelow,fromAbove});
    if(depth==fromLeft) return Contact{b.id,ContactSide::Right,{-1,0},depth};
    if(depth==fromRight) return Contact{b.id,ContactSide::Left,{1,0},depth};
    if(depth==fromBelow) return Contact{b.id,ContactSide::Bottom,{0,-1},depth};
    return Contact{b.id,ContactSide::Top,{0,1},depth};
}
void CollisionSystem::resolve(PlayerState& p,const Contact& c) noexcept {
    const float d=std::max(0.0f,c.penetration);
    switch(c.side) {
    case ContactSide::Bottom: p.position.y-=d; if(p.velocity.y>0) p.velocity.y=0; p.ceilingContact=true; break;
    case ContactSide::Top: p.position.y+=d; if(p.velocity.y<0) p.velocity.y=0; p.grounded=true; break;
    case ContactSide::Left: p.position.x+=d; if(p.velocity.x<0) p.velocity.x=0; p.leftContact=true; break;
    case ContactSide::Right: p.position.x-=d; if(p.velocity.x>0) p.velocity.x=0; p.rightContact=true; break;
    case ContactSide::None: break;
    }
}
std::vector<Aabb> CollisionSystem::buildAabbSnapshot(
    const std::vector<Obb>& objects,
    runtime::WorkerPool* workers,
    std::size_t minimumParallelObjects) {
    std::vector<Aabb> bounds(objects.size());
    const auto calculateRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i)
            bounds[i] = objects[i].bounds();
    };

    if (workers && minimumParallelObjects > 0U &&
        objects.size() >= minimumParallelObjects) {
        workers->parallelFor(objects.size(), 32U, calculateRange);
    } else {
        calculateRange(0U, objects.size());
    }
    return bounds;
}

std::vector<Contact> CollisionSystem::query(
    const Aabb& playerBounds,
    const std::vector<CollisionBody>& bodies,
    runtime::WorkerPool* workers,
    std::size_t minimumParallelBodies) {
    // Each worker reads immutable inputs and writes only its own result slot.
    // Compaction below is deliberately serial to preserve source-vector order.
    std::vector<std::optional<Contact>> detected(bodies.size());
    const auto detectRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i)
            detected[i] = detectAabb(playerBounds, bodies[i]);
    };

    if (workers && minimumParallelBodies > 0U &&
        bodies.size() >= minimumParallelBodies) {
        workers->parallelFor(bodies.size(), 64U, detectRange);
    } else {
        detectRange(0U, bodies.size());
    }

    std::vector<Contact> contacts;
    contacts.reserve(bodies.size());
    for (const auto& contact : detected)
        if (contact) contacts.push_back(*contact);
    return contacts;
}
} // namespace falkana::gameplay
