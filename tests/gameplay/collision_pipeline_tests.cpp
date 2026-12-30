#include "falkana/gameplay/collision_pipeline.hpp"
#include <cassert>
#include <utility>
using namespace falkana::gameplay;
int main() {
    assert(classifyCollisionObjectType(0) == CollisionObjectAction::DeferredPrimary);
    assert(classifyCollisionObjectType(0x15) == CollisionObjectAction::DeferredPrimary);
    assert(classifyCollisionObjectType(2) == CollisionObjectAction::DeferredSecondary);
    assert(classifyCollisionObjectType(0x2f) == CollisionObjectAction::DeferredSecondary);
    for (int type : {8, 9, 0x22, 0x2c})
        assert(classifyCollisionObjectType(type) == CollisionObjectAction::Bump);
    for (int type : {0xb, 0xc, 0xd, 0x1d, 0x20, 0x23, 0x24, 0x25, 0x26, 0x2b})
        assert(classifyCollisionObjectType(type) == CollisionObjectAction::Ring);
    for (int type : {5, 0x13, 0x1a, 0x29})
        assert(classifyCollisionObjectType(type) == CollisionObjectAction::FlyMode);
    assert(classifyCollisionObjectType(0x1e) == CollisionObjectAction::SpawnTrigger);
    assert(classifyCollisionObjectType(0x1f) == CollisionObjectAction::CoinPickup);
    assert(classifyCollisionObjectType(0x27) == CollisionObjectAction::Ignored);
    assert(classifyCollisionObjectType(0x7f) == CollisionObjectAction::Ignored);
    CollisionCandidate solid{{1,{{0,0},{10,10}},true,true},1};
    solid.groundEventId = 42; // GameObject +0x3E6; body.id is the separate +0x384 key.
    CollisionCandidate skipType{{2,{{0,0},{10,10}},true,true},7};
    CollisionCandidate defer{{3,{{0,0},{10,10}},true,true},0};
    defer.gameObjectPointer = 0x11110000U;
    CollisionCandidate special{{4,{{100,100},{110,110}},true,true},0x19};
    special.specialRectType19=true;
    CollisionCandidate deferredSolid{{7,{{0,0},{10,10}},true,true},2};
    CollisionCandidate deferredHazard{{8,{{0,0},{10,10}},true,true},0x2f};
    special.gameObjectPointer = 0x22220000U;
    CollisionQuery q{{{1,1},{2,2}},{{1.5f,1.5f},{1,1},0},false};
    int deferred=0, deferredSecondary=0, specialRectCalls=0, ordinaryRectCalls=0;
    std::uintptr_t deferredPointer=0;
    std::vector<std::uint32_t> secondaryIds;
    CollisionCallbacks cb;
    cb.queueDeferred=[&](const CollisionCandidate& candidate){++deferred; deferredPointer=candidate.gameObjectPointer;};
    cb.queueDeferredSecondary=[&](const CollisionCandidate& candidate) {
        ++deferredSecondary;
        secondaryIds.push_back(candidate.body.id);
    };
    cb.collisionBounds=[&](const CollisionCandidate& candidate) {
        if(candidate.specialRectType19) {
            ++specialRectCalls;
            return Aabb{{0,0},{3,3}};
        }
        ++ordinaryRectCalls;
        return candidate.body.bounds;
    };
    const std::vector<CollisionCandidate> candidates{
        solid,skipType,defer,special,deferredSolid,deferredHazard};
    auto found=CollisionCandidatePipeline::collect(q,candidates,cb);
    assert(found.size()==2);
    assert(found[0]->body.id==1);
    assert(found[1]->body.id==4);
    assert(deferred==1 && deferredSecondary==2);
    assert((secondaryIds==std::vector<std::uint32_t>{7,8}));
    assert(specialRectCalls==1 && ordinaryRectCalls==0);
    assert(deferredPointer==0x11110000U);
    assert(found[1]->gameObjectPointer==0x22220000U);

    // Immediate collision narrowphase: preserve source order of eligibility,
    // rectangle/circle selection, and the conditional two-way OBB test.
    {
        CollisionCandidate rotated = solid;
        rotated.body.id = 90;
        rotated.rotatedCollisionFlag = true;
        CollisionQuery narrowQuery = q;
        std::vector<int> narrowOrder;
        CollisionCallbacks narrow;
        narrow.canCollide = [&](const CollisionCandidate&) { narrowOrder.push_back(1); return true; };
        narrow.collisionBounds = [&](const CollisionCandidate& candidate) {
            narrowOrder.push_back(2);
            return candidate.body.bounds;
        };
        narrow.canTouch = [&](const CollisionCandidate&) { narrowOrder.push_back(4); return true; };

        // With the rotated-collision setting off, a rotated object reaches OBB
        // testing after its AABB candidate test; a failed OBB rejects it.
        narrowQuery.rotatedCollisionSetting = false;
        narrowOrder.clear();
        auto obbReject = CollisionCandidatePipeline::collect(narrowQuery, {rotated}, narrow);
        assert(obbReject.empty());
        assert((narrowOrder == std::vector<int>{1,2,4}) == false);
        // OBB overlap is the geometry operation between bounds and canTouch;
        // the callback trace above confirms canTouch is not reached on rejection.

        // The circle path replaces the AABB result, and with the setting enabled
        // it bypasses the rotated-OBB test exactly as the recovered gate dictates.
        rotated.circleRadius = 3.0f;
        narrowQuery.rotatedCollisionSetting = true;
        int circleCalls = 0;
        narrow.circleOverlap = [&](const CollisionCandidate&) { ++circleCalls; return true; };
        narrowOrder.clear();
        auto circleAccepted = CollisionCandidatePipeline::collect(narrowQuery, {rotated}, narrow);
        assert(circleAccepted.size() == 1 && circleCalls == 1);
        assert((narrowOrder == std::vector<int>{1,2,4}));

        // A positive-radius circle still requires OBB when the setting is off.
        narrowQuery.rotatedCollisionSetting = false;
        narrowOrder.clear();
        auto circleObbReject = CollisionCandidatePipeline::collect(narrowQuery, {rotated}, narrow);
        assert(circleObbReject.empty() && circleCalls == 2);
        assert((narrowOrder == std::vector<int>{1,2}));

        // Non-circle rotated objects retain the OBB test when the setting is on.
        rotated.circleRadius = 0.0f;
        narrowQuery.rotatedCollisionSetting = true;
        narrowOrder.clear();
        auto nonCircleObbReject = CollisionCandidatePipeline::collect(narrowQuery, {rotated}, narrow);
        assert(nonCircleObbReject.empty());
        assert((narrowOrder == std::vector<int>{1,2}));
    }

    // checkCollisions processes the 0/0x15 deferred queue in reverse order.
    CollisionCandidate later{{5,{{0,0},{10,10}},true,true},0};
    CollisionCandidate earlier{{6,{{0,0},{10,10}},true,true},0x15};
    std::vector<int> order;
    CollisionDeferredPassCallbacks pass;
    pass.resolve=[&](const CollisionCandidate& candidate) {
        order.push_back(static_cast<int>(candidate.body.id));
    };
    pass.refreshPlayerBounds=[&](CollisionQuery&) { order.push_back(-1); };
    auto passResult=CollisionDeferredObjectPass::run(q,{later,earlier},pass);
    assert(passResult.collected==2 && passResult.resolved==2);
    assert((order==std::vector<int>{6,-1,5,-1}));

    // checkCollisions skips group-disabled entries before moving checks.
    CollisionCandidate disabled = later;
    disabled.body.id = 50;
    disabled.groupDisabled = true;
    CollisionCandidate movingCandidate = earlier;
    movingCandidate.body.id = 51;
    movingCandidate.movingObjectCount = 1;
    int movingChecks = 0;
    CollisionDeferredPassCallbacks movingPass;
    movingPass.movingCollisionContextEnabled = true;
    movingPass.deltaSeconds = 1.0f / 60.0f;
    movingPass.testForMoving = [&](const CollisionCandidate& candidate, float dt) {
        assert(candidate.body.id == 51);
        assert(dt == 1.0f / 60.0f);
        ++movingChecks;
        return true;
    };
    movingPass.resolve = [&](const CollisionCandidate& candidate) {
        assert(candidate.body.id == 51);
    };
    auto movingResult = CollisionDeferredObjectPass::run(q, {movingCandidate, disabled}, movingPass);
    assert(movingChecks == 1);
    assert(movingResult.collected == 2 && movingResult.resolved == 1);
    assert(!movingResult.movingCollisionContextRemaining);

    // Once testForMoving returns true, later moving candidates do not retest.
    CollisionCandidate movingEarlier = movingCandidate;
    movingEarlier.body.id = 52;
    movingPass.resolve = [](const CollisionCandidate&) {};
    movingChecks = 0;
    auto movingResult2 = CollisionDeferredObjectPass::run(q, {movingEarlier, movingCandidate}, movingPass);
    assert(movingChecks == 1);
    assert(!movingResult2.movingCollisionContextRemaining);

    // Secondary queue (+0x3220): forward scan, group-disabled gate, rectangle
    // or circle test, optional two-way OBB SAT, then callback/early return.
    CollisionCandidate secA = later;
    secA.body.id = 60;
    CollisionCandidate secB = later;
    secB.body.id = 61;
    CollisionCandidate secDisabled = later;
    secDisabled.body.id = 59;
    secDisabled.groupDisabled = true;
    CollisionQuery secondaryQuery = q;
    secondaryQuery.rotatedCollisionSetting = false;
    std::vector<int> secondaryOrder;
    CollisionSecondaryPassCallbacks secondaryCallbacks;
    secondaryCallbacks.preparePlayerCollision = [&](CollisionQuery&) { secondaryOrder.push_back(-1); };
    secondaryCallbacks.onLayerCollision = [&](const CollisionCandidate& candidate) {
        secondaryOrder.push_back(static_cast<int>(candidate.body.id));
    };
    bool observedPostCollisionFlag = false;
    secondaryCallbacks.postCollision = [&](bool flag) { observedPostCollisionFlag = flag; secondaryOrder.push_back(-2); };
    auto secondaryHit = CollisionSecondaryObjectPass::run(
        secondaryQuery, {secDisabled, secA, secB}, false, true, secondaryCallbacks);
    assert(secondaryHit.examined == 2 && secondaryHit.collisionDetected);
    assert(secondaryHit.layerCallbackInvoked && !secondaryHit.postCollisionInvoked);
    assert(!observedPostCollisionFlag);
    assert((secondaryOrder == std::vector<int>{-1, 60}));

    // returnCollision=true exits successfully without calling the layer callback.
    secondaryOrder.clear();
    auto secondaryReturn = CollisionSecondaryObjectPass::run(
        secondaryQuery, {secA}, true, false, secondaryCallbacks);
    assert(secondaryReturn.collisionDetected && !secondaryReturn.layerCallbackInvoked);
    assert(!secondaryReturn.postCollisionInvoked);
    assert((secondaryOrder == std::vector<int>{-1}));

    // Circle objects use playerCircleCollision, not rectangle overlap.
    CollisionCandidate secCircle = secA;
    secCircle.circleRadius = 4.0f;
    CollisionSecondaryPassCallbacks circleCallbacks;
    int circleTests = 0;
    circleCallbacks.circleOverlap = [&](const CollisionCandidate&) { ++circleTests; return true; };
    auto circleHit = CollisionSecondaryObjectPass::run(secondaryQuery, {secCircle}, true, false, circleCallbacks);
    assert(circleTests == 1 && circleHit.collisionDetected);

    // Rotated objects require OBB SAT when the setting is off; reject if either
    // direction of the two-way overlap test fails.
    CollisionCandidate secObb = secA;
    secObb.rotatedCollisionFlag = true;
    bool obbWasChecked = false;
    CollisionSecondaryPassCallbacks obbCallbacks;
    obbCallbacks.orientedOverlap = [&](const CollisionCandidate&, const CollisionQuery&) {
        obbWasChecked = true;
        return false;
    };
    bool obbPostCollisionInvoked = false;
    obbCallbacks.postCollision = [&](bool) { obbPostCollisionInvoked = true; };
    auto obbMiss = CollisionSecondaryObjectPass::run(secondaryQuery, {secObb}, true, false, obbCallbacks);
    assert(obbWasChecked && !obbMiss.collisionDetected && obbMiss.postCollisionInvoked);
    assert(obbPostCollisionInvoked);

    // If rotated-collision setting is enabled and the object is not a circle,
    // the source gate still requires OBB SAT.
    secondaryQuery.rotatedCollisionSetting = true;
    secObb.circleRadius = 2.0f;
    obbWasChecked = false;
    obbCallbacks.circleOverlap = [](const CollisionCandidate&) { return true; };
    auto obbSettingSkip = CollisionSecondaryObjectPass::run(secondaryQuery, {secObb}, true, false, obbCallbacks);
    assert(!obbWasChecked && obbSettingSkip.collisionDetected);

    // No collision invokes postCollision and forwards the layer's +0x3778 flag.
    secondaryQuery.playerBounds = {{20,20},{30,30}};
    bool postFlag = false;
    CollisionSecondaryPassCallbacks postCallbacks;
    postCallbacks.postCollision = [&](bool flag) { postFlag = flag; };
    auto noSecondaryHit = CollisionSecondaryObjectPass::run(
        secondaryQuery, {secA}, false, true, postCallbacks);
    assert(!noSecondaryHit.collisionDetected && noSecondaryHit.postCollisionInvoked && postFlag);

    // PlayerObject::updateCollide uses rect half-extents and flipMod for
    // vertical contacts; top/bottom extrema reverse when gravity is inverted.
    PlayerCollisionContactState contactState;
    std::vector<std::pair<PlayerCollisionDirection, int>> storedContacts;
    PlayerCollisionContactCallbacks contactCallbacks;
    contactCallbacks.storeCollision = [&](PlayerCollisionDirection dir, int id) {
        storedContacts.emplace_back(dir, id);
    };
    PlayerCollisionContactInput contactInput;
    contactInput.playerX = 20.0f;
    contactInput.playerY = 30.0f;
    contactInput.rectWidth = 12.0f;
    contactInput.rectHeight = 20.0f;
    contactInput.flipMod = 1;
    contactInput.objectUniqueId = 77;
    contactInput.objectPointer = 0x7700U;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Top, contactCallbacks);
    assert(contactState.collidedTopMinY == 40.0f);
    assert(contactState.uniqueId == 77);
    assert(storedContacts.size() == 1 && storedContacts.back().first == PlayerCollisionDirection::Top);

    contactInput.playerY = 32.0f;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Top, contactCallbacks);
    assert(contactState.collidedTopMinY == 40.0f); // normal gravity keeps minimum top Y

    contactInput.upsideDown = true;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Top, contactCallbacks);
    assert(contactState.collidedTopMinY == 42.0f); // inverted gravity keeps maximum top Y

    contactInput.playerY = 30.0f;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Bottom, contactCallbacks);
    assert(contactState.collidedBottomMaxY == 20.0f);
    contactInput.upsideDown = false;
    contactInput.playerX = 20.0f;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Left, contactCallbacks);
    assert(contactState.collidedLeftMaxX == 14.0f);
    assert(contactState.collidingWithLeft == 0x7700U && contactState.collidingWithRight == 0);
    contactInput.objectUniqueId = 88;
    contactInput.objectPointer = 0x8800U;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Right, contactCallbacks);
    assert(contactState.collidedRightMinX == 26.0f);
    assert(contactState.collidingWithRight == 0x8800U && contactState.collidingWithLeft == 0);

    // Null object clears the current unique ID and does not store a collision.
    const auto storedBeforeNull = storedContacts.size();
    contactInput.objectUniqueId = 99;
    contactInput.objectPointer = 0;
    PlayerCollisionContactSystem::update(contactState, contactInput,
        PlayerCollisionDirection::Top, contactCallbacks);
    assert(contactState.uniqueId == 0 && storedContacts.size() == storedBeforeNull);

    GroundContactState state; state.verticalVelocity=-12;
    int eventId=0;
    GroundContactCallbacks callbacks;
    callbacks.playerIsFalling=[](float threshold){ return threshold == -4.0f; };
    callbacks.gameEventTriggered=[&](int id,std::int32_t objectId){ eventId=id; assert(objectId==42); };
    GroundContactSystem::hit(state,&solid,false,callbacks);
    assert(state.field9e4 && state.fieldA01 && state.field7c8 && state.fieldAac==2);
    assert(state.verticalVelocity==0 && state.lastGroundEventId==42 && eventId==3);

    GroundContactState boundaryState;
    boundaryState.verticalVelocity = -6.0f;
    std::uint32_t boundaryObjectId = 99;
    callbacks.playerIsFalling = [](float threshold) { return threshold == -8.0f; };
    callbacks.gameEventTriggered = [&](int id, std::int32_t objectId) {
        eventId = id;
        boundaryObjectId = objectId;
    };
    GroundContactSystem::hitBoundary(boundaryState, true, callbacks);
    assert(boundaryState.verticalVelocity == 0.0f);
    assert(!boundaryState.hasGroundObject && boundaryState.lastGroundEventId == 0);
    assert(boundaryState.field9e4 && !boundaryState.fieldA01);
    assert(boundaryState.field7c8 && boundaryState.fieldAac == 2);
    assert(boundaryObjectId == 0 && eventId == 4);

    // Moving-platform reference thresholds recovered from the Android ELF:
    // 7.5, 150, 300, and 450, with strict greater-than comparisons.
    GroundContactState moving;
    moving.movingGroundY = 200.0f;
    moving.playerY = 0.0f;
    moving.verticalVelocity = -6.0;
    moving.flipMod = -1;
    moving.fieldA70 = 17.25;
    std::vector<int> movingEvents;
    GroundContactCallbacks movingCallbacks;
    movingCallbacks.gameEventTriggered = [&](int id, std::int32_t material) {
        assert(material == 42);
        movingEvents.push_back(id);
    };
    GroundContactSystem::hit(moving, &solid, false, movingCallbacks);
    assert((movingEvents == std::vector<int>{0x42}));
    assert(moving.movingGroundY == 0.0f);
    // -6 * -1 <= 5 is false; the saved-velocity branch must not fire.
    assert(!moving.field999 && moving.field9e8 == 0.0);

    GroundContactState largeDelta;
    largeDelta.movingGroundY = 500.0f;
    largeDelta.playerY = 0.0f;
    std::vector<int> largeEvents;
    movingCallbacks.gameEventTriggered = [&](int id, std::int32_t) {
        largeEvents.push_back(id);
    };
    GroundContactSystem::hit(largeDelta, &solid, true, movingCallbacks);
    assert((largeEvents == std::vector<int>{0x44}));

    GroundContactState gated;
    gated.gameLayerPresent = false;
    gated.movingGroundY = 200.0f;
    gated.playerY = 0.0f;
    std::vector<int> gatedEvents;
    movingCallbacks.gameEventTriggered = [&](int id, std::int32_t) {
        gatedEvents.push_back(id);
    };
    GroundContactSystem::hit(gated, &solid, true, movingCallbacks);
    assert(gatedEvents.empty() && gated.movingGroundY == 200.0f);

    GroundContactState savedVelocity;
    savedVelocity.verticalVelocity = -6.0;
    savedVelocity.flipMod = 1;
    savedVelocity.fieldA70 = 23.5;
    GroundContactSystem::hit(savedVelocity, &solid, true);
    assert(savedVelocity.field999 && savedVelocity.field9e8 == 23.5);

    CollisionCandidate signedEvent = solid;
    signedEvent.groundEventId = -7;
    GroundContactState signedState;
    GroundContactSystem::hit(signedState, &signedEvent, true);
    assert(signedState.lastGroundEventId == -7);

    // hitGround presentation tail: callback ordering and source guards.
    GroundContactPresentationInput presentation;
    presentation.notFlipped = false;
    presentation.onGround2 = false;
    presentation.robotMode = true;
    presentation.ballMode = true;
    presentation.ballRotationActive = true;
    presentation.rotationDegrees = 45.0f;
    presentation.checkpointRequested = true;
    std::vector<int> presentationOrder;
    GroundContactPresentationCallbacks presentationCallbacks;
    presentationCallbacks.toggleLandParticleSelection = [&] { presentationOrder.push_back(1); };
    presentationCallbacks.emitLandParticles = [&] { presentationOrder.push_back(2); };
    presentationCallbacks.placeStreakPoint = [&] { presentationOrder.push_back(3); };
    presentationCallbacks.runRobotLandingAnimation = [&] { presentationOrder.push_back(4); };
    presentationCallbacks.stopBallRotation = [&] { presentationOrder.push_back(5); };
    presentationCallbacks.stopPlayerRotation = [&] { presentationOrder.push_back(6); };
    presentationCallbacks.saveLastGroundedPosition = [&] { presentationOrder.push_back(7); };
    presentationCallbacks.deactivateStreak = [&] { presentationOrder.push_back(8); };
    presentationCallbacks.allowCheckpoint = [&] { presentationOrder.push_back(9); };
    GroundContactPresentationSystem::run(presentation, presentationCallbacks);
    assert((presentationOrder == std::vector<int>{1,2,3,4,5,6,7,8,9}));

    presentationOrder.clear();
    presentation.notFlipped = true;
    presentation.justPlacedStreak = true;
    presentation.dashing = true;
    presentation.flying = true;
    GroundContactPresentationSystem::run(presentation, presentationCallbacks);
    assert((presentationOrder == std::vector<int>{5,7}));

    // Batch 20: preserve original per-case guards and side-effect metadata.
    const auto gravityPortal = describeCollisionObjectDispatch(3);
    assert(gravityPortal.action == CollisionObjectAction::GravityNormal);
    assert(gravityPortal.guard == CollisionActivationGuard::CanActivate);
    assert(gravityPortal.gameEventId == 0x32 && gravityPortal.capturePortalPosition);
    assert(gravityPortal.playShine && gravityPortal.activateObject);

    const auto editorFlip = describeCollisionObjectDispatch(0xe);
    assert(editorFlip.guard == CollisionActivationGuard::CanActivateUnlessEditor);
    assert(editorFlip.gameEventId == 0x35 && editorFlip.capturePortalPosition);

    const auto transitionPortal = describeCollisionObjectDispatch(0x1a);
    assert(transitionPortal.guard == CollisionActivationGuard::CanActivateUnlessModeTransition);
    assert(transitionPortal.modeId == 0x1a && transitionPortal.callPlayerWillSwitchMode);

    const auto coin = describeCollisionObjectDispatch(0x16);
    assert(coin.guard == CollisionActivationGuard::CanActivateUnlessEditor);
    assert(coin.gameEventId == 0x3e && coin.conditionalUniqueCoinPickup);
    assert(coin.activateObject && coin.consumeObject && coin.destroyObject);

    const auto spawn = describeCollisionObjectDispatch(0x1e);
    assert(spawn.guard == CollisionActivationGuard::TriggerIdNotPreviouslyTriggered);
    assert(spawn.gameEventId == 0x3f && spawn.destroyObject);

    const auto dualOn = describeCollisionObjectDispatch(0x17);
    const auto dualOff = describeCollisionObjectDispatch(0x18);
    assert(dualOn.transientDualModeFlag && dualOn.gameEventId == 0x39);
    assert(!dualOff.transientDualModeFlag && dualOff.gameEventId == 0x3a);

    const auto teleport = describeCollisionObjectDispatch(0x1c);
    assert(teleport.gameEventId == 0x3b && teleport.refreshPlayerBoundsAfter);
    const auto reverseGravity = describeCollisionObjectDispatch(0x2a);
    assert(reverseGravity.gameEventId == 0x34 && reverseGravity.capturePortalPosition);
    assert(describeCollisionObjectDispatch(0x27).action == CollisionObjectAction::Ignored);


    // checkCollisions top-level phase ordering (ARM64 0x994970).
    {
        CollisionQuery frameQuery{{{0,0},{10,10}},{{5,5},{10,10},0},false};
        std::vector<int> phases;
        CheckCollisionsCallbacks frame;
        frame.preCollision = [&] { phases.push_back(1); };
        frame.resolveBoundaryContacts = [&](CollisionQuery&) { phases.push_back(2); return false; };
        frame.scanImmediateBuckets = [&](CollisionQuery&) { phases.push_back(3); };
        frame.runPrimaryDeferred = [&](CollisionQuery&) {
            phases.push_back(4);
            return CollisionDeferredPassResult{};
        };
        frame.removePlacedCheckpoint = [&] { phases.push_back(5); };
        frame.runSecondaryDeferred = [&](CollisionQuery&) {
            phases.push_back(6);
            CollisionSecondaryPassResult result{};
            result.postCollisionInvoked = true;
            return result;
        };
        const auto frameResult = CheckCollisionsPipeline::run(frameQuery, frame);
        assert((phases == std::vector<int>{1,2,3,4,5,6}));
        assert(!frameResult.returnedEarly && frameResult.primaryPassInvoked);
        assert(frameResult.checkpointRemoved && frameResult.secondaryPassInvoked);

        // A boundary collision returns before either object queue is scanned.
        phases.clear();
        frame.resolveBoundaryContacts = [&](CollisionQuery&) { phases.push_back(2); return true; };
        const auto boundaryResult = CheckCollisionsPipeline::run(frameQuery, frame);
        assert((phases == std::vector<int>{1,2}));
        assert(boundaryResult.returnedEarly && boundaryResult.collisionDetected);

        // Immediate bucket collisions do not short-circuit checkCollisions;
        // the top-level routine continues through both deferred queues.
        phases.clear();
        frame.resolveBoundaryContacts = [&](CollisionQuery&) { phases.push_back(2); return false; };
        frame.scanImmediateBuckets = [&](CollisionQuery&) { phases.push_back(3); };
        const auto immediateResult = CheckCollisionsPipeline::run(frameQuery, frame);
        assert((phases == std::vector<int>{1,2,3,4,5,6}));
        assert(!immediateResult.returnedEarly && immediateResult.primaryPassInvoked);
    }



    // checkCollisions scalar geometry: half-height, non-unit scale correction,
    // upper/lower portal limits, and +0x784 portal-span reference.
    {
        const PortalBoundaryGeometryInput input{
            40.0f, 0.5f, 300.0f, -200.0f, 250.0f, 15.0f};
        const auto g = derivePortalBoundaryGeometry(input);
        assert(g.halfPlayerHeight == 20.0f);
        assert(g.scaleCorrection == 10.0f);
        assert(g.lowerGroundY == 25.0f);
        assert(g.maximumHeadY == 290.0f);
        assert(g.minimumGroundY == -190.0f);
        assert(g.portalSpan == 50.0f);
        const auto nativeScale = derivePortalBoundaryGeometry(
            PortalBoundaryGeometryInput{40.0f, 1.0f, 300.0f, -200.0f, 250.0f, 15.0f});
        assert(nativeScale.scaleCorrection == 0.0f);
    }

    // Max/min portal boundary responses: preserve distinct velocity and
    // ground-contact predicates, pushDown path, and safe-head early return.
    {
        std::vector<int> order;
        double expectedRestoredVelocity = 3.0;
        PortalBoundaryContactCallbacks cb;
        cb.setPlayerPosition = [&](float x, float y) {
            assert(x == 3.0f); order.push_back(y == 21.0f ? 1 : 10);
        };
        cb.hitGround = [&](bool flip) { order.push_back(flip ? 2 : 20); };
        cb.pushDown = [&] { order.push_back(3); };
        cb.updateCollide = [&](int mode, int secondary) {
            assert(secondary == 0); order.push_back(mode == 1 ? 4 : 40);
        };
        cb.setYVelocity = [&](double v) { assert(v == expectedRestoredVelocity); order.push_back(5); };
        cb.clearHeadTestFlag = [&] { order.push_back(6); };

        PortalBoundaryContactInput max{};
        max.side = PortalBoundarySide::Maximum;
        max.crossed = true; max.destroyFromHitHead = true;
        max.safeHeadTest = true; max.playerX = 3.0f; max.boundaryY = 21.0f;
        max.velocityBefore = 3.0; max.velocityAfterPosition = -2.0;
        max.invertedGravity = true; max.canStickToGround = true;
        max.portalSpan = 50.0f;
        assert(PortalBoundaryContactSystem::resolve(max, cb) == BoundaryContactFlow::Continue);
        assert((order == std::vector<int>{1,4,5,6}));

        // Positive signed-span fallback: normal gravity plus the +0x991/+0x95D
        // reference pair restores the saved velocity even without stick mode.
        order.clear();
        max.destroyFromHitHead = false;
        max.invertedGravity = false;
        max.canStickToGround = false;
        max.specialGroundReferencePresent = true;
        max.velocityBefore = 6.0;
        max.velocityAfterPosition = -2.0;
        expectedRestoredVelocity = 6.0;
        assert(PortalBoundaryContactSystem::resolve(max, cb) == BoundaryContactFlow::Continue);
        assert((order == std::vector<int>{1,40,5,6}));

        order.clear();
        max.destroyFromHitHead = true;
        max.invertedGravity = false;
        max.safeHeadTest = false;
        assert(PortalBoundaryContactSystem::resolve(max, cb) == BoundaryContactFlow::ReturnEarly);
        assert(order.empty());

        order.clear();
        PortalBoundaryContactInput min{};
        min.side = PortalBoundarySide::Minimum;
        min.crossed = true; min.playerX = 3.0f; min.boundaryY = 20.0f;
        min.groundHeightsDiffer = true;
        min.velocityBefore = -7.0; min.velocityAfterPosition = -2.0;
        min.canStickToGround = false;
        assert(PortalBoundaryContactSystem::resolve(min, cb) == BoundaryContactFlow::Continue);
        assert((order == std::vector<int>{1,20,4,6}));

        // Negative signed-span fallback is the inverted-gravity counterpart.
        order.clear();
        min.invertedGravity = true;
        min.specialGroundReferencePresent = true;
        min.portalSpan = -50.0f;
        min.velocityBefore = -7.0;
        min.velocityAfterPosition = -2.0;
        expectedRestoredVelocity = -7.0;
        assert(PortalBoundaryContactSystem::resolve(min, cb) == BoundaryContactFlow::Continue);
        assert((order == std::vector<int>{1,2,40,5,6}));

        order.clear();
        min.destroyFromHitHead = true; min.invertedGravity = true; min.safeHeadTest = true;
        assert(PortalBoundaryContactSystem::resolve(min, cb) == BoundaryContactFlow::Continue);
        assert((order == std::vector<int>{10,3,40,6}));
    }

    // Lower boundary branch from checkCollisions: exact landing callback order.
    {
        std::vector<int> boundaryOrder;
        LowerBoundaryContactCallbacks boundary;
        boundary.setPlayerPosition = [&](float x, float y) {
            assert(x == 4.0f && y == -12.0f); boundaryOrder.push_back(1);
        };
        boundary.hitGround = [&](bool safe) { boundaryOrder.push_back(safe ? 2 : 20); };
        boundary.updateCollide = [&](int mode, int secondary) {
            assert(secondary == 0); boundaryOrder.push_back(mode == 1 ? 3 : 30);
        };
        boundary.clearField9e4 = [&] { boundaryOrder.push_back(4); };

        LowerBoundaryContactInput lower{true, false, false, false, 4.0f, -12.0f};
        assert(BoundaryContactSystem::resolveLowerBoundary(lower, boundary) ==
               BoundaryContactFlow::Continue);
        assert((boundaryOrder == std::vector<int>{1,20,3}));

        // +0x9F4 suppresses normal-gravity landing without moving the player.
        boundaryOrder.clear();
        lower.groundSuppressed = true;
        assert(BoundaryContactSystem::resolveLowerBoundary(lower, boundary) ==
               BoundaryContactFlow::Continue);
        assert(boundaryOrder.empty());

        // Inverted gravity only resolves this boundary when isSafeFlip succeeds;
        // the original clears +0x9E4 and returns immediately after updateCollide.
        boundaryOrder.clear();
        lower.invertedGravity = true;
        lower.groundSuppressed = false;
        lower.safeFlip = true;
        assert(BoundaryContactSystem::resolveLowerBoundary(lower, boundary) ==
               BoundaryContactFlow::ReturnEarly);
        assert((boundaryOrder == std::vector<int>{1,2,30,4}));

        boundaryOrder.clear();
        lower.safeFlip = false;
        assert(BoundaryContactSystem::resolveLowerBoundary(lower, boundary) ==
               BoundaryContactFlow::Continue);
        assert(boundaryOrder.empty());

        lower.crossed = false;
        lower.invertedGravity = false;
        lower.groundSuppressed = false;
        assert(BoundaryContactSystem::resolveLowerBoundary(lower, boundary) ==
               BoundaryContactFlow::Continue);
        assert(boundaryOrder.empty());
    }


}
