#pragma once

#include "Gd22ResetCollisionLog.h"
#include "Gd22ActivateStreak.h"
#include "Gd22UpdateSpecial.h"
#include "Gd22VerifiedPhysics.h"
#include "CollisionPass.h"
#include "TriggerDispatcher.h"

#include <array>
#include <cstdint>
#include <vector>

namespace falkana::gameplay {

// Typed boundary for the subset of PlayerObject state whose offsets and
// native predicates have been verified against GD 2.2081 ARM64.
// This is an adapter input/state container, not a replacement PlayerObject.
struct Gd22LivePlayerState {
    double gravity{0.0};          // native PlayerObject +0x7a8
    double yVelocity{0.0};        // native PlayerObject +0x978
    double referenceHeight{0.0};  // native PlayerObject +0x7e0
    double currentHeight{0.0};    // native PlayerObject +0xa70

    bool upsideDown{false};       // +0xa69
    bool gravityFlipped{false};   // +0x997
    bool mode991{false};          // +0x991
    bool mode992{false};          // +0x992
    bool mode994{false};          // +0x994
    bool mode99c{false};          // +0x99c
    bool flag99b{false};           // +0x99b
    bool flagB40{false};           // +0xb40
    bool flag549{false};           // +0x549

    Gd22CollisionLogSlots collisionLog{};
    Gd22StopRotationState rotation{};
    Gd22ActivateStreakState streakActivation{};
    Gd22DeactivateStreakState streak{};
    Gd22UpdateSpecialState specialUpdate{};
};

struct Gd22PlayerPredicateSnapshot {
    bool safeFlip{false};
    bool movingUp{false};
    bool falling{false};
    bool fallingBugged{false};
    bool flying{false};
    int flipMod{1};
};

class Gd22LivePlayerStateAdapter final {
public:
    // Shared contact gate and stable dispatch order for the existing GD22
    // touch-trigger collision path. The caller still owns native object lookup
    // and invokes the returned trigger callbacks in order.
    static bool touchTriggerContact(
        const Rect& playerOuter, const Rect& triggerBounds,
        bool isTrigger, bool touchTriggered) noexcept {
        return CollisionPass::touchTriggerContact(
            playerOuter, triggerBounds, isTrigger, touchTriggered);
    }

    static std::vector<TriggerDispatch> orderTouchTriggerBatch(
        const std::vector<TriggerCandidate>& candidates,
        const std::vector<ActivationRecord>& activations) {
        return TriggerDispatcher::orderEligible(candidates, activations);
    }

    static Gd22UpdateSpecialResult updateSpecial(
        Gd22LivePlayerState& state, float deltaTime,
        std::uint32_t rawPositionWord50) noexcept {
        return Gd22UpdateSpecial::apply(state.specialUpdate, deltaTime, rawPositionWord50);
    }

    static Gd22PlayerPredicateSnapshot evaluate(
        const Gd22LivePlayerState& state, float fallingThreshold) noexcept {
        Gd22PlayerPredicateSnapshot result;
        result.safeFlip = Gd22VerifiedPhysics::isSafeFlip({
            state.referenceHeight, state.currentHeight, fallingThreshold
        });
        result.movingUp = Gd22VerifiedPhysics::playerIsMovingUp(
            {state.yVelocity, state.gravityFlipped});
        result.falling = Gd22VerifiedPhysics::playerIsFalling(
            {state.yVelocity, state.gravityFlipped, fallingThreshold});
        result.fallingBugged = Gd22VerifiedPhysics::playerIsFallingBugged({
            state.gravity, state.yVelocity, state.upsideDown,
            state.gravityFlipped, state.flag99b, state.flagB40,
            state.mode99c, state.flag549
        });
        result.flying = Gd22VerifiedPhysics::isFlying({
            state.mode991, state.mode992, state.mode994, state.mode99c
        });
        result.flipMod = Gd22VerifiedPhysics::flipMod(state.gravityFlipped);
        return result;
    }

    static void stopRotation(Gd22LivePlayerState& state) noexcept {
        Gd22StopRotation::apply(state.rotation);
    }

    static Gd22ActivateStreakPlan activateStreak(
        Gd22LivePlayerState& state, const Gd22ActivateStreakInputs& inputs) noexcept {
        return Gd22ActivateStreak::apply(state.streakActivation, inputs);
    }

    static Gd22DeactivateStreakPlan deactivateStreak(
        Gd22LivePlayerState& state, bool argument) noexcept {
        return Gd22DeactivateStreak::apply(state.streak, argument);
    }

    template <typename Dictionary>
    static void resetCollisionLog(
        Gd22LivePlayerState& state,
        const std::array<Dictionary*, 4>& dictionaries,
        bool resetHistory) {
        Gd22ResetCollisionLog::apply(dictionaries, state.collisionLog, resetHistory);
    }
};

} // namespace falkana::gameplay
