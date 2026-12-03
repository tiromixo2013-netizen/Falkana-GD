#include "SimulationClock.h"
#include "PlayerMotionKernel.h"
#include "ObjectCollision.h"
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
    return 0;
}
