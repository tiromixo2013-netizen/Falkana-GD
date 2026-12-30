#include "falkana/gameplay/collision_pipeline.hpp"
#include "falkana/runtime/worker_pool.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace falkana::gameplay {

CollisionObjectAction classifyCollisionObjectType(int objectType) noexcept {
    switch (objectType) {
    case 0:
    case 0x15: return CollisionObjectAction::DeferredPrimary;
    case 2:
    case 0x2f: return CollisionObjectAction::DeferredSecondary;
    case 3: return CollisionObjectAction::GravityNormal;
    case 4: return CollisionObjectAction::GravityInverted;
    case 5:
    case 0x13:
    case 0x1a:
    case 0x29: return CollisionObjectAction::FlyMode;
    case 6: return CollisionObjectAction::CubeMode;
    case 8:
    case 9:
    case 0x22:
    case 0x2c: return CollisionObjectAction::Bump;
    case 10: return CollisionObjectAction::GravityBump;
    case 0xb:
    case 0xc:
    case 0xd:
    case 0x1d:
    case 0x20:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x2b: return CollisionObjectAction::Ring;
    case 0xe: return CollisionObjectAction::FlipGravityOn;
    case 0xf: return CollisionObjectAction::FlipGravityOff;
    case 0x10: return CollisionObjectAction::RollMode;
    case 0x11: return CollisionObjectAction::MiniMode;
    case 0x12: return CollisionObjectAction::NormalScale;
    case 0x14:
    case 0x2d: return CollisionObjectAction::Trigger;
    case 0x16:
    case 0x1f: return CollisionObjectAction::CoinPickup;
    case 0x17: return CollisionObjectAction::DualModeOn;
    case 0x18: return CollisionObjectAction::DualModeOff;
    case 0x19: return CollisionObjectAction::Slope;
    case 0x1b: return CollisionObjectAction::RobotMode;
    case 0x1c: return CollisionObjectAction::Teleport;
    case 0x1e: return CollisionObjectAction::SpawnTrigger;
    case 0x21: return CollisionObjectAction::SpiderMode;
    case 0x28: return CollisionObjectAction::TouchObject;
    case 0x2a: return CollisionObjectAction::ReverseGravity;
    case 0x2e: return CollisionObjectAction::SpecialRing;
    default: return CollisionObjectAction::Ignored;
    }
}

CollisionObjectDispatchInfo describeCollisionObjectDispatch(int objectType) noexcept {
    CollisionObjectDispatchInfo info{};
    info.action = classifyCollisionObjectType(objectType);
    switch (objectType) {
    case 3: case 4:
        info.guard = CollisionActivationGuard::CanActivate;
        info.gameEventId = objectType == 3 ? 0x32 : 0x33;
        info.capturePortalPosition = info.playShine = info.activateObject = true;
        break;
    case 5: case 0x13: case 0x1a: case 0x29:
        info.guard = (objectType == 0x1a || objectType == 0x29)
            ? CollisionActivationGuard::CanActivateUnlessModeTransition
            : CollisionActivationGuard::CanActivate;
        info.modeId = static_cast<std::int8_t>(objectType);
        info.callPlayerWillSwitchMode = info.playShine = info.activateObject = true;
        break;
    case 6:
        info.guard = CollisionActivationGuard::CanActivate;
        info.modeId = 6;
        info.capturePortalPosition = info.callPlayerWillSwitchMode = info.playShine = info.activateObject = true;
        break;
    case 0x19: case 0x2e:
        info.refreshPlayerBoundsAfter = true;
        break;
    case 8: case 9: case 0x22: case 0x2c: case 10:
    case 0xb: case 0xc: case 0xd: case 0x1d: case 0x20:
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x2b:
    case 0x14: case 0x2d: case 0x28:
        break;
    case 0xe: case 0xf:
        info.guard = CollisionActivationGuard::CanActivateUnlessEditor;
        info.gameEventId = objectType == 0xe ? 0x35 : 0x36;
        info.capturePortalPosition = info.playShine = info.activateObject = true;
        break;
    case 0x10: case 0x1b: case 0x21:
        info.guard = CollisionActivationGuard::CanActivate;
        info.callPlayerWillSwitchMode = info.playShine = info.activateObject = true;
        info.modeId = static_cast<std::int8_t>(objectType);
        break;
    case 0x11: case 0x12:
        info.guard = CollisionActivationGuard::CanActivate;
        info.gameEventId = objectType == 0x11 ? 0x37 : 0x38;
        info.capturePortalPosition = info.playShine = info.activateObject = true;
        break;
    case 0x16:
        info.guard = CollisionActivationGuard::CanActivateUnlessEditor;
        info.gameEventId = 0x3e;
        info.activateObject = info.consumeObject = info.destroyObject = true;
        info.conditionalUniqueCoinPickup = true;
        break;
    case 0x17: case 0x18:
        info.guard = CollisionActivationGuard::CanActivate;
        info.gameEventId = objectType == 0x17 ? 0x39 : 0x3a;
        info.capturePortalPosition = info.playShine = info.activateObject = true;
        info.transientDualModeFlag = objectType == 0x17;
        break;
    case 0x1c:
        info.guard = CollisionActivationGuard::CanActivate;
        info.gameEventId = 0x3b;
        info.activateObject = info.refreshPlayerBoundsAfter = true;
        break;
    case 0x1e:
        info.guard = CollisionActivationGuard::TriggerIdNotPreviouslyTriggered;
        info.gameEventId = 0x3f;
        info.activateObject = info.consumeObject = info.destroyObject = true;
        break;
    case 0x1f:
        info.guard = CollisionActivationGuard::EditorAndTriggerIdNotPreviouslyTriggered;
        info.gameEventId = 0x3e;
        info.activateObject = info.consumeObject = info.destroyObject = true;
        info.conditionalUniqueCoinPickup = true;
        break;
    case 0x2a:
        info.guard = CollisionActivationGuard::CanActivate;
        info.gameEventId = 0x34;
        info.capturePortalPosition = info.playShine = info.activateObject = true;
        break;
    default:
        break;
    }
    return info;
}

namespace {
std::vector<const CollisionCandidate*> collectOrderedCandidates(
    const CollisionQuery& query, const std::vector<const CollisionCandidate*>& objects,
    const CollisionCallbacks& callbacks) {
    std::vector<const CollisionCandidate*> result;
    result.reserve(objects.size());
    for (const auto* candidate : objects) {
        const auto& object = *candidate;
        if (!object.body.enabled || object.objectType == 7 || object.excludedFlag28a || object.excludedFlag3ba) continue;
        if (object.objectType == 0 || object.objectType == 0x15) {
            if (callbacks.queueDeferred) callbacks.queueDeferred(object);
            continue;
        }
        if (object.objectType == 2 || object.objectType == 0x2f) {
            if (callbacks.queueDeferredSecondary) callbacks.queueDeferredSecondary(object);
            continue;
        }
        if (callbacks.canCollide && !callbacks.canCollide(object)) continue;
        // The original calls GameObject::getObjectRect (+0x520) for
        // ordinary candidates and the special widened rectangle getter
        // (+0x528) for type 0x19. The adapter callback represents that
        // engine-selected rectangle in both cases.
        const Aabb bounds = callbacks.collisionBounds
            ? callbacks.collisionBounds(object) : object.body.bounds;
        bool hit = query.playerBounds.overlaps(bounds);
        if (object.circleRadius > 0.0f) hit = callbacks.circleOverlap && callbacks.circleOverlap(object);
        if (!hit) continue;
        if (object.rotatedCollisionFlag &&
            (!query.rotatedCollisionSetting || object.circleRadius <= 0.0f) &&
            !object.orientedBounds.overlaps(query.playerObb)) continue;
        if (callbacks.canTouch && !callbacks.canTouch(object)) continue;
        result.push_back(&object);
    }
    return result;
}
} // namespace

std::vector<const CollisionCandidate*> CollisionCandidatePipeline::collect(
    const CollisionQuery& query, const std::vector<CollisionCandidate>& objects,
    const CollisionCallbacks& callbacks) {
    std::vector<const CollisionCandidate*> ordered;
    ordered.reserve(objects.size());
    for (const auto& object : objects) ordered.push_back(&object);
    return collectOrderedCandidates(query, ordered, callbacks);
}

std::vector<const CollisionCandidate*> CollisionCandidatePipeline::collectSection(
    const CollisionQuery& query, GameObjectSectionIndex& sections,
    SectionCoordinate section, SecondarySectionFamily family,
    const std::vector<CollisionCandidate>& objects,
    const CollisionCallbacks& callbacks) {
    // Section buckets contain GameObject unique IDs (+0x384), not pointers.
    // Resolve them against the immutable frame snapshot, preserving bucket order.
    std::unordered_map<SectionObjectId, const CollisionCandidate*> byId;
    byId.reserve(objects.size());
    for (const auto& object : objects)
        if (object.sectionObjectId) byId.emplace(*object.sectionObjectId, &object);
    if (family == SecondarySectionFamily::None) return {};
    // The recovered dirty bitmap belongs to non-effect buckets. Sort those lazily
    // only after add/remove; collision-block buckets keep their current insertion
    // order here (their reset-time sort is a separate lifecycle operation).
    if (family == SecondarySectionFamily::NonEffect &&
        sections.isNonEffectSectionDirty(section))
        (void)sections.sortSecondarySection(section, family);
    const auto& bucket = family == SecondarySectionFamily::NonEffect
        ? sections.nonEffect(section) : sections.collisionBlocks(section);
    std::vector<const CollisionCandidate*> ordered;
    ordered.reserve(bucket.size());
    for (const auto id : bucket) {
        const auto found = byId.find(id);
        if (found != byId.end()) ordered.push_back(found->second);
    }
    return collectOrderedCandidates(query, ordered, callbacks);
}


std::vector<const CollisionCandidate*> CollisionCandidatePipeline::collectGlobalSecondary(
    const CollisionQuery& query, const GameObjectSectionIndex& sections,
    SecondarySectionFamily family, const std::vector<CollisionCandidate>& objects,
    const CollisionCallbacks& callbacks) {
    if (family == SecondarySectionFamily::None) return {};
    const auto& bucket = family == SecondarySectionFamily::NonEffect
        ? sections.globalNonEffect() : sections.globalCollisionBlocks();
    std::unordered_map<SectionObjectId, const CollisionCandidate*> byId;
    byId.reserve(objects.size());
    for (const auto& object : objects)
        if (object.sectionObjectId) byId.emplace(*object.sectionObjectId, &object);
    std::vector<const CollisionCandidate*> ordered;
    ordered.reserve(bucket.size());
    for (const auto id : bucket) {
        const auto found = byId.find(id);
        if (found != byId.end()) ordered.push_back(found->second);
    }
    // The recovered global vectors are traversed separately from section buckets.
    // Preserve their stored order: no inferred sorting or section merge.
    return collectOrderedCandidates(query, ordered, callbacks);
}


namespace {
constexpr float kRecoveredSectionCoordinateCap = 10'000'000.0f;

std::int32_t clampSectionIndex(float value, std::size_t maximum) noexcept {
    if (!(value > 0.0f)) return 0;
    const float capped = std::min(value, static_cast<float>(maximum));
    if (capped >= static_cast<float>(std::numeric_limits<std::int32_t>::max()))
        return std::numeric_limits<std::int32_t>::max();
    return static_cast<std::int32_t>(capped); // ARM float-to-int truncates toward zero.
}

std::int32_t rectangleMinimumSection(float coordinate, float scale,
                                     std::size_t maximum) noexcept {
    if (!(coordinate > 0.0f)) return 0;
    const float cappedCoordinate = std::min(coordinate, kRecoveredSectionCoordinateCap);
    const float scaled = scale * cappedCoordinate - 1.0f;
    if (!(scaled > 0.0f)) return 0;
    return clampSectionIndex(scaled, maximum);
}

std::int32_t rectangleMaximumSection(float coordinate, float scale,
                                     std::size_t maximum) noexcept {
    if (!(coordinate > 0.0f)) return 1;
    const float cappedCoordinate = std::min(coordinate, kRecoveredSectionCoordinateCap);
    const float scaled = scale * cappedCoordinate + 1.0f;
    return clampSectionIndex(scaled, maximum);
}
} // namespace

std::vector<SectionCoordinate> planRectangleCollisionBlockSections(
    Aabb objectRect, float outerScale, float middleScale,
    std::size_t outerSectionCount,
    const std::vector<std::size_t>& middleBucketCounts) {
    std::vector<SectionCoordinate> ordered;
    if (outerSectionCount == 0U || middleBucketCounts.empty() ||
        !std::isfinite(outerScale) || !std::isfinite(middleScale)) return ordered;

    const auto outerMaximum = outerSectionCount - 1U;
    const std::int32_t outerBegin = rectangleMinimumSection(
        objectRect.min.x, outerScale, outerMaximum);
    const std::int32_t outerEnd = rectangleMaximumSection(
        objectRect.max.x, outerScale, outerMaximum);
    const std::int32_t middleBegin = rectangleMinimumSection(
        objectRect.min.y, middleScale,
        static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    const std::int32_t middleEnd = rectangleMaximumSection(
        objectRect.max.y, middleScale,
        static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));

    if (outerBegin > outerEnd || outerBegin < 0) return ordered;
    // Use a wider induction variable so even a saturated int32 end cannot overflow.
    for (std::int64_t outerWide = outerBegin; outerWide <= outerEnd; ++outerWide) {
        const auto outer = static_cast<std::int32_t>(outerWide);
        const auto outerIndex = static_cast<std::size_t>(outer);
        if (outerIndex >= middleBucketCounts.size() ||
            middleBucketCounts[outerIndex] == 0U) continue;
        const auto bucketLast = std::min<std::size_t>(
            middleBucketCounts[outerIndex] - 1U,
            static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
        const std::int32_t clampedMiddleEnd = std::min(
            middleEnd, static_cast<std::int32_t>(bucketLast));
        for (std::int32_t middle = middleBegin;
             middle <= clampedMiddleEnd; ++middle) {
            ordered.push_back({outer, middle});
        }
    }
    return ordered;
}

std::vector<SectionCoordinate> planNearbyCollisionBlockSections(
    SectionCoordinate target, std::size_t outerSectionCount,
    const std::vector<std::size_t>& middleBucketCounts) {
    std::vector<SectionCoordinate> ordered;
    if (target.outer < 0 || target.middle < 0 || outerSectionCount == 0U ||
        middleBucketCounts.empty()) return ordered;
    const auto outer = static_cast<std::size_t>(target.outer);
    if (outer >= outerSectionCount) return ordered;
    const std::size_t outerBegin = outer == 0U ? 0U : outer - 1U;
    const std::size_t outerEnd = std::min(outer + 1U, outerSectionCount - 1U);
    const auto middle = static_cast<std::size_t>(target.middle);
    const std::size_t middleBegin = middle == 0U ? 0U : middle - 1U;
    const std::size_t middleEnd = middle + 1U;
    for (std::size_t x = outerBegin; x <= outerEnd; ++x) {
        if (x >= middleBucketCounts.size() || middleBucketCounts[x] == 0U) continue;
        const std::size_t yEnd = std::min(middleEnd, middleBucketCounts[x] - 1U);
        if (middleBegin > yEnd) continue;
        for (std::size_t y = middleBegin; y <= yEnd; ++y)
            ordered.push_back({static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)});
    }
    return ordered;
}

std::vector<const CollisionCandidate*> CollisionCandidatePipeline::collectCollisionBlocks(
    const CollisionQuery& query, GameObjectSectionIndex& sections,
    const std::vector<SectionCoordinate>& orderedSections,
    const std::vector<CollisionCandidate>& objects,
    const CollisionCallbacks& callbacks) {
    std::vector<const CollisionCandidate*> result;
    // Keep the binary caller's section traversal order. Each section bucket has
    // already received its reset-time unique-ID ordering.
    for (const SectionCoordinate section : orderedSections) {
        auto hits = collectSection(query, sections,
            section, SecondarySectionFamily::CollisionBlock, objects, callbacks);
        result.insert(result.end(), hits.begin(), hits.end());
    }
    // updateCollisionBlocks scans the global extended-collision block vector
    // after its region's per-section buckets; never merge or sort these entries.
    auto global = collectGlobalSecondary(query, sections,
        SecondarySectionFamily::CollisionBlock, objects, callbacks);
    result.insert(result.end(), global.begin(), global.end());
    return result;
}



CollisionBlockSectionScanResult CollisionBlockSectionScan::runRectangle(
    const CollisionCandidate& target, const GameObjectSectionIndex& sections,
    Aabb objectRect, float outerScale, float middleScale,
    std::size_t outerSectionCount,
    const std::vector<std::size_t>& middleBucketCounts,
    const std::vector<CollisionCandidate>& objectSnapshot,
    const CollisionBlockNarrowphaseCallbacks& callbacks,
    runtime::WorkerPool* workers, std::size_t minimumParallelCount) {
    const auto orderedSections = planRectangleCollisionBlockSections(
        objectRect, outerScale, middleScale, outerSectionCount, middleBucketCounts);
    return run(target, sections, orderedSections, objectSnapshot, callbacks,
               workers, minimumParallelCount);
}

CollisionBlockSectionScanResult CollisionBlockSectionScan::runNearby(
    const CollisionCandidate& target, const GameObjectSectionIndex& sections,
    SectionCoordinate targetSection, std::size_t outerSectionCount,
    const std::vector<std::size_t>& middleBucketCounts,
    const std::vector<CollisionCandidate>& objectSnapshot,
    const CollisionBlockNarrowphaseCallbacks& callbacks,
    runtime::WorkerPool* workers, std::size_t minimumParallelCount) {
    const auto orderedSections = planNearbyCollisionBlockSections(
        targetSection, outerSectionCount, middleBucketCounts);
    return run(target, sections, orderedSections, objectSnapshot, callbacks,
               workers, minimumParallelCount);
}

CollisionBlockSectionScanResult CollisionBlockSectionScan::run(
    const CollisionCandidate& target,
    const GameObjectSectionIndex& sections,
    const std::vector<SectionCoordinate>& orderedSections,
    const std::vector<CollisionCandidate>& objectSnapshot,
    const CollisionBlockNarrowphaseCallbacks& callbacks,
    runtime::WorkerPool* workers, std::size_t minimumParallelCount) {
    CollisionBlockSectionScanResult result{};
    std::unordered_map<SectionObjectId, const CollisionCandidate*> byUniqueId;
    byUniqueId.reserve(objectSnapshot.size());
    for (const CollisionCandidate& object : objectSnapshot) {
        if (object.sectionObjectId)
            byUniqueId.emplace(*object.sectionObjectId, &object);
    }

    const auto scanBucket = [&](const std::vector<SectionObjectId>& ids) {
        ++result.bucketsVisited;
        std::vector<CollisionCandidate> bucket;
        bucket.reserve(ids.size());
        for (const SectionObjectId id : ids) {
            const auto found = byUniqueId.find(id);
            if (found == byUniqueId.end()) continue;
            bucket.push_back(*found->second);
            ++result.candidatesResolved;
        }
        // Finish this bucket's callbacks before reading the next section. The
        // original layer may mutate section membership during those callbacks.
        result.callbacksInvoked += CollisionBlockNarrowphase::run(
            target, bucket, callbacks, workers, minimumParallelCount);
    };

    for (const SectionCoordinate section : orderedSections) {
        ++result.sectionsVisited;
        scanBucket(sections.collisionBlocks(section));
    }
    // The binary scans +0x35E8 global collision blocks after every local bucket.
    scanBucket(sections.globalCollisionBlocks());
    return result;
}

std::size_t CollisionBlockNarrowphase::run(
    const CollisionCandidate& target,
    const std::vector<CollisionCandidate>& candidates,
    const CollisionBlockNarrowphaseCallbacks& callbacks,
    runtime::WorkerPool* workers, std::size_t minimumParallelCount) {
    // +0x384 is the GameObject unique ID. Never substitute CollisionBody::id.
    if (!target.sectionObjectId || !callbacks.onCollisionBlock) return 0;

    const Aabb& targetBounds = target.body.bounds;
    std::vector<std::uint8_t> aabbPassed(candidates.size(), 0U);
    const auto testRange = [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i) {
            const CollisionCandidate& candidate = candidates[i];
            if (candidate.excludedFlag28a || !candidate.sectionObjectId ||
                *candidate.sectionObjectId == *target.sectionObjectId) continue;
            const Aabb& bounds = candidate.body.bounds;
            // Pure independent broad-phase math; no game state or callbacks.
            aabbPassed[i] = static_cast<std::uint8_t>(
                bounds.min.x <= targetBounds.max.x &&
                targetBounds.min.x <= bounds.max.x &&
                bounds.min.y <= targetBounds.max.y &&
                targetBounds.min.y <= bounds.max.y);
        }
    };

    if (workers && workers->workerCount() > 0U &&
        minimumParallelCount > 0U && candidates.size() >= minimumParallelCount) {
        const std::size_t participants = workers->workerCount() + 1U;
        const std::size_t grain = std::max<std::size_t>(
            1U, (candidates.size() + participants - 1U) / participants);
        workers->parallelFor(candidates.size(), grain, testRange);
    } else {
        testRange(0U, candidates.size());
    }

    std::size_t invoked = 0;
    // Stateful OBB checks and game-facing callbacks remain serial and ordered.
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (aabbPassed[i] == 0U) continue;
        const CollisionCandidate& candidate = candidates[i];
        if (target.rotatedCollisionFlag || candidate.rotatedCollisionFlag) {
            if (!callbacks.overlaps1Way ||
                !callbacks.overlaps1Way(target.orientedBounds, candidate.orientedBounds) ||
                !callbacks.overlaps1Way(candidate.orientedBounds, target.orientedBounds)) continue;
        }
        callbacks.onCollisionBlock(target.collisionBlockKey, candidate.collisionBlockKey);
        ++invoked;
    }
    return invoked;
}

CollisionDeferredPassResult CollisionDeferredObjectPass::run(
    CollisionQuery query, const std::vector<CollisionCandidate>& deferredObjects,
    const CollisionDeferredPassCallbacks& passCallbacks) {
    CollisionDeferredPassResult result{};
    result.collected = deferredObjects.size();
    bool movingContext = passCallbacks.movingCollisionContextEnabled;

    // checkCollisions walks the type-0/type-0x15 list from count-1 down to 0.
    // The candidate list is already the deferred queue; do not re-run the
    // immediate collisionCheckObjects filters or its object-type dispatcher.
    for (auto it = deferredObjects.rbegin(); it != deferredObjects.rend(); ++it) {
        const CollisionCandidate& candidate = *it;
        const bool groupDisabled = passCallbacks.isGroupDisabled
            ? passCallbacks.isGroupDisabled(candidate)
            : candidate.groupDisabled;
        if (groupDisabled) continue;

        // Exact order: group-disabled gate, optional moving-object test, then
        // current cached player-vs-object rectangle overlap.
        if (movingContext && candidate.movingObjectCount > 0 && passCallbacks.testForMoving) {
            movingContext = !passCallbacks.testForMoving(candidate, passCallbacks.deltaSeconds);
        }

        const bool eligible = passCallbacks.canResolve
            ? passCallbacks.canResolve(candidate, query)
            : query.playerBounds.overlaps(candidate.body.bounds);
        if (!eligible || !passCallbacks.resolve) continue;

        passCallbacks.resolve(candidate);
        ++result.resolved;
        if (passCallbacks.refreshPlayerBounds)
            passCallbacks.refreshPlayerBounds(query);
    }
    result.movingCollisionContextRemaining = movingContext;
    return result;
}

CollisionSecondaryPassResult CollisionSecondaryObjectPass::run(
    CollisionQuery query, const std::vector<CollisionCandidate>& deferredObjects,
    bool returnCollision, bool postCollisionFlag,
    const CollisionSecondaryPassCallbacks& callbacks) {
    CollisionSecondaryPassResult result{};
    // checkCollisions refreshes the player's rectangle, then calls vtable +0x610
    // before scanning the second queue in forward insertion order.
    if (callbacks.preparePlayerCollision) callbacks.preparePlayerCollision(query);

    for (const CollisionCandidate& candidate : deferredObjects) {
        ++result.examined;
        const bool groupDisabled = callbacks.isGroupDisabled
            ? callbacks.isGroupDisabled(candidate) : candidate.groupDisabled;
        if (groupDisabled) continue;

        const Aabb objectBounds = callbacks.objectBounds
            ? callbacks.objectBounds(candidate) : candidate.body.bounds;
        bool overlaps = false;
        if (candidate.circleRadius <= 0.0f) {
            // CCRect edge comparisons are inclusive in the original branch.
            overlaps = query.playerBounds.overlaps(objectBounds);
        } else if (callbacks.circleOverlap) {
            overlaps = callbacks.circleOverlap(candidate);
        }
        if (!overlaps) continue;

        // The OBB gate is byte +0x2E8 && (!setting +0x1B7 || radius <= 0).
        if (candidate.rotatedCollisionFlag &&
            (!query.rotatedCollisionSetting || candidate.circleRadius <= 0.0f)) {
            const bool orientedOverlap = callbacks.orientedOverlap
                ? callbacks.orientedOverlap(candidate, query)
                : candidate.orientedBounds.overlaps(query.playerObb);
            if (!orientedOverlap) continue;
        }

        result.collisionDetected = true;
        if (!returnCollision && callbacks.onLayerCollision) {
            callbacks.onLayerCollision(candidate);
            result.layerCallbackInvoked = true;
        }
        // Both successful paths return immediately; postCollision is skipped.
        return result;
    }

    if (callbacks.postCollision) {
        callbacks.postCollision(postCollisionFlag);
        result.postCollisionInvoked = true;
    }
    return result;
}

PortalBoundaryGeometry derivePortalBoundaryGeometry(
    const PortalBoundaryGeometryInput& in) noexcept {
    PortalBoundaryGeometry out{};
    out.halfPlayerHeight = in.playerHeight * 0.5f;
    if (in.playerScale != 1.0f) {
        out.scaleCorrection = in.playerHeight * (1.0f - in.playerScale) * 0.5f;
    }
    out.lowerGroundY = out.halfPlayerHeight + in.baseGroundOffset -
                       out.scaleCorrection;
    out.maximumHeadY = in.maxPortalY - out.halfPlayerHeight +
                       out.scaleCorrection;
    out.minimumGroundY = out.halfPlayerHeight + in.minPortalY -
                         out.scaleCorrection;
    out.portalSpan = in.maxPortalY - in.layerMaxPortalY;
    return out;
}

BoundaryContactFlow PortalBoundaryContactSystem::resolve(
    const PortalBoundaryContactInput& in,
    const PortalBoundaryContactCallbacks& cb) {
    if (!in.crossed) return BoundaryContactFlow::Continue;

    const int inverted = in.invertedGravity ? 1 : 0;
    if (in.side == PortalBoundarySide::Maximum) {
        // Max portal: destroyFromHitHead && !inverted selects pushDown.
        const bool push = in.destroyFromHitHead && !in.invertedGravity;
        if (push && !in.safeHeadTest) return BoundaryContactFlow::ReturnEarly;

        const bool stick = in.invertedGravity &&
                           in.canStickToGround && in.portalSpan != 0.0f;
        if (cb.setPlayerPosition) cb.setPlayerPosition(in.playerX, in.boundaryY);
        if (push) {
            if (cb.pushDown) cb.pushDown();
        } else if (in.velocityAfterPosition > 0.0 && cb.hitGround) {
            cb.hitGround(!in.invertedGravity);
        }
        if (cb.updateCollide) cb.updateCollide(inverted, 0);

        // Original bVar8 path: inverted + canStick + nonzero span restores
        // only when the saved velocity is greater than the post-position one.
        // Otherwise (or when that path is inactive), the signed positive-span
        // fallback requires the +0x991/+0x95D reference pair.
        const bool restoreFromStick = stick &&
            in.velocityBefore > in.velocityAfterPosition;
        const bool restoreFromReference = !push && !restoreFromStick &&
            in.portalSpan > 0.0f && !in.invertedGravity &&
            in.specialGroundReferencePresent;
        if ((restoreFromStick || restoreFromReference) && cb.setYVelocity) {
            cb.setYVelocity(in.velocityBefore);
        }
    } else {
        // Min portal: the +1 Y correction is used only when sticking is
        // unavailable and the two layer ground-height references differ.
        const bool push = in.destroyFromHitHead && in.invertedGravity;
        if (push && !in.safeHeadTest) return BoundaryContactFlow::ReturnEarly;

        const bool stick = !in.invertedGravity &&
                           in.canStickToGround && in.portalSpan != 0.0f;
        float y = in.boundaryY;
        if (!push && !in.canStickToGround && in.groundHeightsDiffer) y += 1.0f;

        if (cb.setPlayerPosition) cb.setPlayerPosition(in.playerX, y);
        if (push) {
            if (cb.pushDown) cb.pushDown();
        } else if ((!in.dualOrSpecialState || in.velocityAfterPosition < 0.0) &&
                   cb.hitGround) {
            cb.hitGround(in.invertedGravity);
        }
        if (cb.updateCollide) cb.updateCollide(!inverted, 0);

        // Minimum-boundary counterpart: signed negative-span fallback while
        // inverted gravity is distinct from the normal-gravity stick path.
        const bool restoreFromStick = stick &&
            in.velocityBefore < in.velocityAfterPosition;
        const bool restoreFromReference = !push && !restoreFromStick &&
            in.portalSpan < 0.0f && in.invertedGravity &&
            in.specialGroundReferencePresent;
        if ((restoreFromStick || restoreFromReference) && cb.setYVelocity) {
            cb.setYVelocity(in.velocityBefore);
        }
    }

    if (cb.clearHeadTestFlag) cb.clearHeadTestFlag();
    return BoundaryContactFlow::Continue;
}

BoundaryContactFlow BoundaryContactSystem::resolveLowerBoundary(
    const LowerBoundaryContactInput& input,
    const LowerBoundaryContactCallbacks& callbacks) {
    if (!input.crossed) return BoundaryContactFlow::Continue;

    if (!input.invertedGravity) {
        if (!input.groundSuppressed) {
            if (callbacks.setPlayerPosition)
                callbacks.setPlayerPosition(input.playerX, input.boundaryY);
            if (callbacks.hitGround) callbacks.hitGround(false);
            if (callbacks.updateCollide) callbacks.updateCollide(1, 0);
        }
        return BoundaryContactFlow::Continue;
    }

    if (!input.safeFlip) return BoundaryContactFlow::Continue;
    if (callbacks.setPlayerPosition)
        callbacks.setPlayerPosition(input.playerX, input.boundaryY);
    if (callbacks.hitGround) callbacks.hitGround(true);
    if (callbacks.updateCollide) callbacks.updateCollide(0, 0);
    if (callbacks.clearField9e4) callbacks.clearField9e4();
    return BoundaryContactFlow::ReturnEarly;
}

CheckCollisionsResult CheckCollisionsPipeline::run(
    CollisionQuery& query, const CheckCollisionsCallbacks& callbacks) {
    CheckCollisionsResult result{};
    if (callbacks.preCollision) callbacks.preCollision();

    // Vertical floor/ceiling handling occurs before any object bucket scans.
    if (callbacks.resolveBoundaryContacts && callbacks.resolveBoundaryContacts(query)) {
        result.returnedEarly = true;
        result.collisionDetected = true;
        return result;
    }

    // collisionCheckObjects is called for each spatial bucket before the
    // reverse-order type-0/type-0x15 deferred pass.
    if (callbacks.scanImmediateBuckets) callbacks.scanImmediateBuckets(query);

    if (callbacks.runPrimaryDeferred) {
        (void)callbacks.runPrimaryDeferred(query);
        result.primaryPassInvoked = true;
    }

    // The checkpoint is removed after the primary deferred list, before the
    // independent forward-order type-2/type-0x2F pass.
    if (callbacks.removePlacedCheckpoint) {
        callbacks.removePlacedCheckpoint();
        result.checkpointRemoved = true;
    }

    if (callbacks.runSecondaryDeferred) {
        const CollisionSecondaryPassResult secondary =
            callbacks.runSecondaryDeferred(query);
        result.secondaryPassInvoked = true;
        result.collisionDetected = secondary.collisionDetected;
        result.returnedEarly = secondary.collisionDetected;
    }
    return result;
}

void PlayerCollisionContactSystem::update(
    PlayerCollisionContactState& state,
    const PlayerCollisionContactInput& in,
    PlayerCollisionDirection direction,
    const PlayerCollisionContactCallbacks& callbacks) noexcept {
    const float halfHeight = in.rectHeight * 0.5f;
    const float halfWidth = in.rectWidth * 0.5f;
    const int uniqueId = in.objectPointer ? in.objectUniqueId : 0;
    state.uniqueId = uniqueId;

    auto store = [&] {
        if (uniqueId && callbacks.storeCollision)
            callbacks.storeCollision(direction, uniqueId);
    };

    switch (direction) {
    case PlayerCollisionDirection::Top: {
        const float y = in.playerY + static_cast<float>(in.flipMod) * halfHeight;
        if (state.collidedTopMinY == 0.0f) {
            state.collidedTopMinY = y;
        } else if (in.upsideDown) {
            if (state.collidedTopMinY < y) state.collidedTopMinY = y;
        } else if (state.collidedTopMinY > y) {
            state.collidedTopMinY = y;
        }
        store();
        break;
    }
    case PlayerCollisionDirection::Bottom: {
        const float y = in.playerY - static_cast<float>(in.flipMod) * halfHeight;
        if (state.collidedBottomMaxY == 0.0f) {
            state.collidedBottomMaxY = y;
        } else if (in.upsideDown) {
            if (state.collidedBottomMaxY > y) state.collidedBottomMaxY = y;
        } else if (state.collidedBottomMaxY < y) {
            state.collidedBottomMaxY = y;
        }
        store();
        break;
    }
    case PlayerCollisionDirection::Left: {
        float x = in.playerX - halfWidth;
        if (state.collidedLeftMaxX != 0.0f && state.collidedLeftMaxX >= x)
            x = state.collidedLeftMaxX;
        state.collidedLeftMaxX = x;
        if (uniqueId) {
            store();
            state.collidingWithLeft = in.objectPointer;
            state.collidingWithRight = 0;
        }
        break;
    }
    case PlayerCollisionDirection::Right: {
        float x = in.playerX + halfWidth;
        if (state.collidedRightMinX != 0.0f && state.collidedRightMinX <= x)
            x = state.collidedRightMinX;
        state.collidedRightMinX = x;
        if (uniqueId) {
            store();
            state.collidingWithRight = in.objectPointer;
            state.collidingWithLeft = 0;
        }
        break;
    }
    }
}

void GroundContactSystem::hit(GroundContactState& state,
                              const CollisionCandidate* object,
                              bool param2,
                              const GroundContactCallbacks& callbacks) noexcept {
    // ARM64: signed GameObject +0x3E6 is sign-extended into PlayerObject +0x9C4.
    const std::int32_t eventId = object
        ? static_cast<std::int32_t>(object->groundEventId) : 0;
    state.lastGroundEventId = eventId;
    state.fieldAf8 = false;
    const double preHitVelocity = state.verticalVelocity;

    // The game-event block is guarded by GJBaseGameLayer* (+0xC18) and !+0x994.
    if (state.gameLayerPresent && !state.field994) {
        if (callbacks.playerIsFalling && callbacks.gameEventTriggered) {
            if (callbacks.playerIsFalling(-14.0f)) {
                callbacks.gameEventTriggered(5, eventId);
            } else if (callbacks.playerIsFalling(-8.0f)) {
                callbacks.gameEventTriggered(4, eventId);
            } else if (callbacks.playerIsFalling(-4.0f)) {
                callbacks.gameEventTriggered(3, eventId);
            } else if (callbacks.playerIsFalling(-1.0f)) {
                callbacks.gameEventTriggered(state.field9e4 ? 1 : 2, eventId);
            }
        }

        // +0xC34 stores the moving-ground Y reference. These are exact binary
        // float thresholds recovered from DAT_0072D658/65C/660 and 7.5f.
        if (state.movingGroundY != 0.0f) {
            const float delta = std::abs(state.movingGroundY - state.playerY);
            if (callbacks.gameEventTriggered && delta > 0.0f) {
                if (delta > 450.0f) callbacks.gameEventTriggered(0x44, eventId);
                else if (delta > 300.0f) callbacks.gameEventTriggered(0x43, eventId);
                else if (delta > 150.0f) callbacks.gameEventTriggered(0x42, eventId);
                else if (delta > 7.5f) callbacks.gameEventTriggered(0x41, eventId);
            }
            state.movingGroundY = 0.0f;
        }
    }

    // setYVelocity(0.0, type) and the +0xAE9 clear are unconditional.
    state.verticalVelocity = 0.0;
    state.fieldAe9 = false;

    // The original tests the saved pre-reset velocity multiplied by flipMod().
    if (preHitVelocity * static_cast<double>(state.flipMod) <= 5.0) {
        state.field999 = true;
        state.field9e8 = state.fieldA70;
    }

    // Preserve the old +0x9E4 value until the final landing-state write.
    state.field9e4 = true;
    state.fieldA01 = !param2;
    state.field7c8 = true;
    state.fieldAac = 2;
}

void GroundContactPresentationSystem::run(
    const GroundContactPresentationInput& in,
    const GroundContactPresentationCallbacks& cb) noexcept {
    if (!in.notFlipped && !in.onGround2 && !in.levelFlipping && !in.hidden) {
        if (cb.toggleLandParticleSelection) cb.toggleLandParticleSelection();
        if (cb.emitLandParticles) cb.emitLandParticles();
    }

    if (!in.justPlacedStreak && cb.placeStreakPoint) cb.placeStreakPoint();

    if (!in.onGround2 && !in.dashing) {
        if (in.robotMode && cb.runRobotLandingAnimation)
            cb.runRobotLandingAnimation();
        else if (in.spiderMode && cb.runSpiderLandingAnimation)
            cb.runSpiderLandingAnimation();
    }

    if (in.ballMode) {
        if (in.ballRotationActive) {
            if (cb.stopBallRotation) cb.stopBallRotation();
        } else if (cb.runBallRotation) {
            cb.runBallRotation();
        }
    }

    if (!in.flying && !in.onSlope && !in.wasOnSlope &&
        std::fmod(in.rotationDegrees, 90.0f) != 0.0f &&
        cb.stopPlayerRotation) {
        cb.stopPlayerRotation();
    }

    if (cb.saveLastGroundedPosition) cb.saveLastGroundedPosition();

    if (!in.flying && in.checkpointRequested) {
        if (cb.deactivateStreak) cb.deactivateStreak();
        if (cb.allowCheckpoint) cb.allowCheckpoint();
    }
}

void GroundContactSystem::hitBoundary(
    GroundContactState& state, bool safeFlip,
    const GroundContactCallbacks& callbacks) noexcept {
    hit(state, nullptr, safeFlip, callbacks);
}

} // namespace falkana::gameplay
