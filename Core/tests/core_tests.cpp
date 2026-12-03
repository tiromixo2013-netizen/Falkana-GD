#include "SimulationClock.h"
#include "PlayerMotionKernel.h"
#include "ObjectCollision.h"
#include "CollisionPass.h"
#include "TriggerDispatcher.h"
#include "PortalTransition.h"
#include "RendererBackend.h"

#include <cmath>
#include <iostream>

static bool near(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

int main() {
    using falkana::core::SimulationClock;
    SimulationClock clock(10.0, 8);
    int ticks = 0;
    const auto first = clock.advance(0.25, [&](double dt) {
        if (!near(dt, 0.1)) return;
        ++ticks;
    });
    if (ticks != 2 || first.steps != 2 ||
        !near(first.interpolation, 0.5) || first.droppedSeconds != 0.0) {
        std::cerr << "fixed-step accumulation test failed\n";
        return 1;
    }

    SimulationClock bounded(10.0, 2);
    const auto paused = bounded.advance(2.05, [](double) {});
    if (paused.steps != 2 || !near(paused.droppedSeconds, 1.8) ||
        !near(paused.interpolation, 0.5)) {
        std::cerr << "bounded catch-up test failed\n";
        return 2;
    }

    using namespace falkana::engine;
    RendererCapabilities caps{};
    caps.vulkanCompiled = true;
    caps.vulkanRuntimeAvailable = true;
    caps.vulkanApiVersion = (1u << 22) | (1u << 12);
    if (checkBackend(RendererBackend::Vulkan, caps) != BackendAvailability::Available) {
        std::cerr << "Vulkan 1.1 capability test failed\n";
        return 3;
    }
    caps.openGLESCompiled = true;
    caps.openGLESRuntimeAvailable = true;
    caps.openGLESMajor = 3;
    if (checkBackend(RendererBackend::OpenGLES, caps) != BackendAvailability::Available) {
        std::cerr << "OpenGL ES 3 capability test failed\n";
        return 4;
    }

    using namespace falkana::gameplay;
    PlayerMotionState cube{}; cube.onGround=true; cube.holding=true;
    PlayerMotionKernel::updateJump(cube, 0.015);
    if(cube.onGround || !cube.rising || cube.verticalVelocity<=0) return 5;
    PlayerMotionState ball{}; ball.mode=PlayerMode::Ball; ball.onGround=true; ball.holding=true;
    PlayerMotionKernel::updateJump(ball,0.015);
    if(!ball.gravityFlipped || ball.onGround || ball.holding || ball.verticalVelocity<=0 || ball.verticalVelocity>=ball.jumpHeight) return 6;
    PlayerMotionState ship{}; ship.mode=PlayerMode::Ship; ship.holding=true;
    PlayerMotionKernel::updateJump(ship,0.015);
    if(ship.verticalVelocity<=0) return 7;
    PlayerMotionState flipped{}; flipped.verticalVelocity=10;
    PlayerMotionKernel::setGravityFlipped(flipped,true);
    if(!flipped.gravityFlipped || !near(flipped.verticalVelocity,5)) return 8;

    using falkana::gameplay::ObjectCollision;
    using falkana::gameplay::Hitbox;
    using falkana::gameplay::ObjectTransform;
    using falkana::gameplay::CollisionEligibility;
    using falkana::gameplay::Rect;
    CollisionEligibility decoration{}; decoration.decoration=true;
    if (ObjectCollision::wantsBounds(decoration)) return 9;
    CollisionEligibility touchTrigger{}; touchTrigger.trigger=true;
    if (ObjectCollision::wantsBounds(touchTrigger)) return 10;
    touchTrigger.touchTriggered=true;
    if (!ObjectCollision::wantsBounds(touchTrigger)) return 11;
    ObjectTransform transform{}; transform.position={100.0,200.0};
    const Rect box=ObjectCollision::transformHitbox(Hitbox{30.0,20.0,-15.0,-10.0},transform);
    if (!near(box.x,85.0)||!near(box.y,190.0)||!near(box.width,30.0)||!near(box.height,20.0)) return 12;
    transform.rotationDegrees=90.0;
    const Rect rotated=ObjectCollision::transformHitbox(Hitbox{30.0,20.0,-15.0,-10.0},transform);
    if (!near(rotated.x,90.0)||!near(rotated.y,185.0)||!near(rotated.width,20.0)||!near(rotated.height,30.0)) return 13;
    if (!ObjectCollision::intersects(Rect{0,0,10,10},Rect{9,9,4,4}) ||
        ObjectCollision::intersects(Rect{0,0,10,10},Rect{10,0,4,4})) return 14;
    if (!near(ObjectCollision::slopeY(Rect{0,0,30,30},15,true,false,false),15.0)) return 15;

    using falkana::gameplay::CollisionPass;
    using falkana::gameplay::HazardShape;
    const Rect playerBox{0,0,10,10};
    if (!CollisionPass::hazardContact(playerBox,HazardShape{{15,5},5,{}})) return 16;
    if (CollisionPass::hazardContact(playerBox,HazardShape{{16,5},5,{}})) return 17;
    if (!CollisionPass::hazardContact(playerBox,HazardShape{{},0,Rect{9,9,3,3}})) return 18;
    const Rect fallback=CollisionPass::hazardFallbackBounds(Vec2{50,60},Hitbox{0,0,0,0});
    if (!near(fallback.x,47)||!near(fallback.y,54)||!near(fallback.width,6)||!near(fallback.height,12)) return 19;
    const Rect explicitHazard=CollisionPass::hazardFallbackBounds(Vec2{50,60},Hitbox{12,6,-3,-6});
    if (!near(explicitHazard.x,47)||!near(explicitHazard.y,54)||!near(explicitHazard.width,12)||!near(explicitHazard.height,6)) return 20;
    if (!CollisionPass::touchTriggerContact(playerBox,Rect{9,9,3,3},true,true) ||
        CollisionPass::touchTriggerContact(playerBox,Rect{9,9,3,3},true,false) ||
        CollisionPass::touchTriggerContact(playerBox,Rect{9,9,3,3},false,true)) return 21;
    if (!CollisionPass::solidContact(playerBox,Rect{9,9,3,3}) ||
        CollisionPass::solidContact(playerBox,Rect{10,0,3,3})) return 22;

    const Rect coinFallback=CollisionPass::coinBounds(Vec2{50,60},Rect{});
    if (!near(coinFallback.x,28)||!near(coinFallback.y,38)||
        !near(coinFallback.width,44)||!near(coinFallback.height,44)) return 25;
    const Rect coinExpanded=CollisionPass::coinBounds(Vec2{},Rect{10,20,30,40});
    if (!near(coinExpanded.x,4)||!near(coinExpanded.y,14)||
        !near(coinExpanded.width,42)||!near(coinExpanded.height,52)) return 26;
    const Rect portalFallback=CollisionPass::portalBounds(Vec2{50,60},Rect{});
    if (!near(portalFallback.x,22)||!near(portalFallback.y,-6)||
        !near(portalFallback.width,56)||!near(portalFallback.height,132)) return 27;
    const Rect portalExpanded=CollisionPass::portalBounds(Vec2{},Rect{10,20,86,34});
    if (!near(portalExpanded.x,2)||!near(portalExpanded.y,4)||
        !near(portalExpanded.width,102)||!near(portalExpanded.height,66)) return 28;

    const auto normalBounds=CollisionPass::playerBounds(Vec2{100,200},false);
    if (!near(normalBounds.outer.x,85)||!near(normalBounds.outer.y,185)||
        !near(normalBounds.outer.width,30)||!near(normalBounds.inner.x,96.25)||
        !near(normalBounds.inner.width,7.5)) return 23;
    const auto miniBounds=CollisionPass::playerBounds(Vec2{100,200},true);
    if (!near(miniBounds.outer.x,91)||!near(miniBounds.outer.width,18)||
        !near(miniBounds.inner.x,96.25)||!near(miniBounds.inner.width,7.5)) return 24;

    using namespace falkana::gameplay;
    std::vector<TriggerCandidate> candidates{
        {4,1,TriggerKind::LetterBlock,5,false},
        {9,1,TriggerKind::Ring,3,false}, {7,1,TriggerKind::TouchTrigger,2,true},
        {8,1,TriggerKind::ModePortal,1,false}, {6,1,TriggerKind::JumpPad,4,false},
        {5,1,TriggerKind::CoinPickup,0,false}
    };
    const auto ordered=TriggerDispatcher::order(candidates);
    if(ordered.size()!=6 || ordered[0].candidate.kind!=TriggerKind::CoinPickup ||
       ordered[1].candidate.kind!=TriggerKind::LetterBlock ||
       ordered[2].candidate.kind!=TriggerKind::ModePortal ||
       ordered[3].candidate.kind!=TriggerKind::TouchTrigger ||
       ordered[4].candidate.kind!=TriggerKind::Ring ||
       ordered[5].candidate.kind!=TriggerKind::JumpPad) return 29;
    std::vector<ActivationRecord> activated;
    TriggerCandidate ring{42,1,TriggerKind::Ring,0,false};
    if(!TriggerDispatcher::shouldDispatch(ring,activated)) return 30;
    TriggerDispatcher::markActivated(ring,activated);
    if(TriggerDispatcher::shouldDispatch(ring,activated)) return 31;
    TriggerCandidate ring2{42,2,TriggerKind::Ring,0,false};
    if(!TriggerDispatcher::shouldDispatch(ring2,activated)) return 32;
    TriggerCandidate touch{43,1,TriggerKind::TouchTrigger,0,false};
    if(TriggerDispatcher::shouldDispatch(touch,activated)) return 33;
    touch.touchTriggered=true;
    if(!TriggerDispatcher::shouldDispatch(touch,activated)) return 34;
    TriggerDispatcher::clearPlayer(1,activated);
    if(!activated.empty()) return 35;
    PortalState portal{};
    PortalCommand modeCmd{}; modeCmd.effect=PortalEffect::SetMode; modeCmd.mode=PlayerMode::Wave;
    auto modeResult=PortalTransition::apply(portal,modeCmd);
    if(!modeResult.accepted || !modeResult.modeChanged || portal.mode!=PlayerMode::Wave) return 36;
    PortalCommand gravityCmd{}; gravityCmd.effect=PortalEffect::SetGravity; gravityCmd.enabled=true;
    auto gravityResult=PortalTransition::apply(portal,gravityCmd);
    if(!gravityResult.gravityChanged || !portal.gravityFlipped) return 37;
    PortalCommand mirrorCmd{}; mirrorCmd.effect=PortalEffect::SetMirror; mirrorCmd.enabled=true;
    if(!PortalTransition::apply(portal,mirrorCmd).mirrorChanged || !portal.mirrored) return 38;
    PortalCommand dualCmd{}; dualCmd.effect=PortalEffect::SetDual; dualCmd.enabled=true;
    if(!PortalTransition::apply(portal,dualCmd).dualChanged || !portal.dual) return 39;
    PortalCommand miniCmd{}; miniCmd.effect=PortalEffect::SetMini; miniCmd.enabled=true;
    if(!PortalTransition::apply(portal,miniCmd).sizeChanged || !portal.mini) return 40;
    PortalCommand teleportCmd{}; teleportCmd.effect=PortalEffect::Teleport; teleportCmd.targetX=321.5; teleportCmd.targetY=654.25;
    auto teleportResult=PortalTransition::apply(portal,teleportCmd);
    if(!teleportResult.teleported || !near(portal.x,321.5) || !near(portal.y,654.25)) return 41;
    return 0;
}
