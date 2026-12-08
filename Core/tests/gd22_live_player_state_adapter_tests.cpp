#include "Gd22LivePlayerStateAdapter.h"

#include <array>
#include <cassert>
#include <vector>

namespace {
struct FakeDictionary {
    int clearCount{0};
    void removeAllObjects() { ++clearCount; }
};
}

int main() {
    using namespace falkana::gameplay;

    // The existing collision contact predicate and stable dispatcher are now
    // exposed through the same adapter entry point used by the player ports.
    const Rect player{0, 0, 20, 20};
    const Rect overlappingTrigger{10, 10, 12, 12};
    assert(Gd22LivePlayerStateAdapter::touchTriggerContact(
        player, overlappingTrigger, true, true));
    assert(!Gd22LivePlayerStateAdapter::touchTriggerContact(
        player, overlappingTrigger, true, false));
    assert(!Gd22LivePlayerStateAdapter::touchTriggerContact(
        player, overlappingTrigger, false, true));

    const std::vector<TriggerCandidate> triggerBatch{
        {30, 1, TriggerKind::Hazard, 0, false},
        {31, 1, TriggerKind::TouchTrigger, 1, false},
        {32, 1, TriggerKind::TouchTrigger, 2, true},
        {33, 1, TriggerKind::Ring, 3, false},
        {33, 1, TriggerKind::Ring, 4, false}
    };
    const std::vector<ActivationRecord> noActivations;
    const auto touchDispatch =
        Gd22LivePlayerStateAdapter::orderTouchTriggerBatch(
            triggerBatch, noActivations);
    assert(touchDispatch.size() == 3);
    assert(touchDispatch[0].candidate.objectId == 32);
    assert(touchDispatch[0].stage == CollisionStage::TouchTrigger);
    assert(touchDispatch[1].candidate.objectId == 30);
    assert(touchDispatch[2].candidate.objectId == 33);
    assert(touchDispatch[2].stage == CollisionStage::GameplayInteraction);

    Gd22LivePlayerState state;
    state.referenceHeight = 100.0;
    state.currentHeight = 100.25;
    state.yVelocity = 4.0;
    auto normal = Gd22LivePlayerStateAdapter::evaluate(state, 0.5f);
    assert(normal.safeFlip);
    assert(normal.movingUp);
    assert(!normal.falling);
    assert(normal.flipMod == 1);

    state.currentHeight = 101.0;
    assert(!Gd22LivePlayerStateAdapter::evaluate(state, 0.5f).safeFlip);

    state.gravityFlipped = true;
    state.yVelocity = -4.0;
    auto flipped = Gd22LivePlayerStateAdapter::evaluate(state, 0.5f);
    assert(flipped.movingUp);
    assert(!flipped.falling);
    assert(flipped.flipMod == -1);

    state.mode992 = true;
    assert(Gd22LivePlayerStateAdapter::evaluate(state, 0.5f).flying);

    state.mode992 = false;
    state.mode99c = true;
    state.gravity = 0.5;
    state.yVelocity = 0.0;
    assert(Gd22LivePlayerStateAdapter::evaluate(state, 0.5f).fallingBugged);

    std::array<FakeDictionary, 4> owned{};
    std::array<FakeDictionary*, 4> dictionaries{
        &owned[0], &owned[1], &owned[2], &owned[3]
    };
    state.collisionLog = {10, 20, 30, 40, 50, 60};
    Gd22LivePlayerStateAdapter::resetCollisionLog(state, dictionaries, false);
    for (const auto& dictionary : owned) assert(dictionary.clearCount == 1);
    assert(state.collisionLog.slot5cc == 20);
    assert(state.collisionLog.slot5c8 == 10);
    assert(state.collisionLog.slot5b8 == -1);
    assert(state.collisionLog.slot5bc == -1);
    assert(state.collisionLog.slot5c0 == -1);
    assert(state.collisionLog.slot5c4 == -1);

    state.collisionLog = {1, 2, 3, 4, 5, 6};
    Gd22LivePlayerStateAdapter::resetCollisionLog(state, dictionaries, true);
    assert(state.collisionLog.slot5cc == -1);
    assert(state.collisionLog.slot5c8 == -1);

    state.rotation = {true, true, true, 3.5f};
    Gd22LivePlayerStateAdapter::stopRotation(state);
    assert(!state.rotation.rotationActive708);
    assert(!state.rotation.rotationActive709);
    assert(!state.rotation.rotationActive658);
    assert(state.rotation.rotationSpeed700 == 0.0f);

    state.streakActivation = {0, 0, 1};
    const auto activationPlan = Gd22LivePlayerStateAdapter::activateStreak(
        state, {.levelFlipping = false, .gameManagerFlag25a = 0});
    assert(activationPlan.activate);
    assert(activationPlan.resumeMotionStreak);
    assert(activationPlan.prepareHardStreak);
    assert(activationPlan.invokeHardStreakVirtual380);
    assert(activationPlan.hardStreakVirtual380Argument == -1);
    assert(state.streakActivation.streakActive950 == 1);

    state.streak = {2, 1, 1};
    const auto streakPlan = Gd22LivePlayerStateAdapter::deactivateStreak(state, false);
    assert(streakPlan.fadeOutStreak);
    assert(state.streak.streakActive950 == 0);
    assert(streakPlan.fadeConstant == Gd22StreakFadeConstant::NativeConstant729a0c);
    return 0;
}
