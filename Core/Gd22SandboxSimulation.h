#pragma once

#include "CollisionPass.h"
#include "PlayerMotionKernel.h"
#include "PortalTransition.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace falkana::gameplay {

// Isolated deterministic test harness. This is deliberately NOT wired into the
// production Geometry Dash runtime and does not claim RobTop gameplay parity.
enum class SandboxTrack : std::uint8_t { JumpTiming, HazardCollision, GravityPortal };
enum class SandboxResult : std::uint8_t { Running, Passed, Crashed };

struct SandboxSnapshot {
    double x{0.0};
    double y{0.0};
    double verticalVelocity{0.0};
    bool grounded{true};
    bool gravityFlipped{false};
    SandboxResult result{SandboxResult::Running};
    std::uint64_t steps{0};
};

class Gd22SandboxSimulation final {
public:
    explicit Gd22SandboxSimulation(SandboxTrack track) noexcept : _track(track) {
        _motion.onGround = true;
    }

    const SandboxSnapshot& snapshot() const noexcept { return _state; }
    SandboxTrack track() const noexcept { return _track; }

    void step(double dt, bool jumpPressed) noexcept {
        if (_state.result != SandboxResult::Running || !std::isfinite(dt) || dt <= 0.0)
            return;
        dt = std::min(dt, 1.0 / 30.0);
        _motion.holding = jumpPressed;
        _motion.justHeld = jumpPressed && !_wasJumpPressed;
        _motion.onGround = _state.grounded;
        // The extracted motion constants are expressed per 60 Hz simulation frame,
        // while the scene supplies elapsed seconds. Convert only the integration
        // interval; keep position integration in seconds below.
        constexpr double kReferenceFrameRate = 60.0;
        const double frameDt = dt * kReferenceFrameRate;
        PlayerMotionKernel::updateJump(_motion, frameDt);
        _state.verticalVelocity = _motion.verticalVelocity;
        _state.y += _motion.verticalVelocity * frameDt;
        _state.x += _speed * dt;

        // The sandbox floor is an explicit test boundary, not a replacement
        // for the native slope/ground collision dispatcher.
        if (!_state.gravityFlipped && _state.y <= 0.0) {
            _state.y = 0.0;
            PlayerMotionKernel::hitGround(_motion);
            _state.verticalVelocity = 0.0;
            _state.grounded = true;
        } else {
            _state.grounded = false;
        }

        if (_track == SandboxTrack::GravityPortal && !_portalApplied && _state.x >= 7.0) {
            PortalState portal;
            portal.gravityFlipped = _state.gravityFlipped;
            PortalCommand command;
            command.effect = PortalEffect::SetGravity;
            command.enabled = true;
            const auto applied = PortalTransition::apply(portal, command);
            if (applied.accepted && applied.gravityChanged) {
                _state.gravityFlipped = portal.gravityFlipped;
                PlayerMotionKernel::setGravityFlipped(_motion, portal.gravityFlipped);
                _portalApplied = true;
            }
        }

        if (_track == SandboxTrack::HazardCollision && _state.x >= 4.5 && _state.x <= 5.5) {
            const auto bounds = CollisionPass::playerBounds({_state.x, _state.y + 0.5}, false);
            HazardShape spike;
            spike.center = {5.0, 0.35};
            spike.radius = 0.42;
            spike.bounds = {4.65, 0.0, 0.7, 0.7};
            if (CollisionPass::hazardContact(bounds.outer, spike))
                _state.result = SandboxResult::Crashed;
        }

        if (_state.x >= _finishX && _state.result == SandboxResult::Running)
            _state.result = SandboxResult::Passed;
        _wasJumpPressed = jumpPressed;
        ++_state.steps;
    }

private:
    SandboxTrack _track;
    PlayerMotionState _motion{};
    SandboxSnapshot _state{};
    double _speed{4.0};
    double _finishX{12.0};
    bool _portalApplied{false};
    bool _wasJumpPressed{false};
};

} // namespace falkana::gameplay
