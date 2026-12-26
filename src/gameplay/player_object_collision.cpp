#include "falkana/gameplay/player_object_collision.hpp"
#include <algorithm>
#include <cmath>

namespace falkana::gameplay {
namespace {
bool finiteBox(const Aabb& b) noexcept {
    return b.valid() && std::isfinite(b.min.x) && std::isfinite(b.min.y) &&
           std::isfinite(b.max.x) && std::isfinite(b.max.y);
}
float overlapX(const Aabb& a, const Aabb& b) noexcept {
    return std::min(a.max.x,b.max.x)-std::max(a.min.x,b.min.x);
}
float overlapY(const Aabb& a, const Aabb& b) noexcept {
    return std::min(a.max.y,b.max.y)-std::max(a.min.y,b.min.y);
}
}

SlopeSupportTraversalResult PlayerObjectCollisionResolver::traverseSlopeSupport(
    const Aabb& inputRect, const Aabb& playerRect,
    const std::vector<SlopeSupportCandidate>& candidates,
    const SlopeSupportTraversalGates& gates,
    const SlopeSupportTraversalCallbacks& callbacks) noexcept {
    SlopeSupportTraversalResult r{};
    if (!finiteBox(inputRect) || !finiteBox(playerRect) ||
        !callbacks.intersectsInputRect || !callbacks.intersectsPlayerRect ||
        !callbacks.slopeYPos || !callbacks.slopeFloorTop) return r;
    if (gates.mode994 && gates.signedB48 < 1) return r;
    if (!gates.mode988 && !gates.mode989 && !gates.hasMode6E0) return r;
    r.traversalEnabled = true;
    r.scanAllCandidates = gates.mode988 || gates.mode989 || !gates.trackedObjectAvailable;
    const double lo = inputRect.min.y;
    const double hi = inputRect.max.y;
    for (const auto& c : candidates) {
        ++r.candidatesVisited;
        if (!c.modeEligible || (!r.scanAllCandidates && !c.trackedObject)) continue;
        // The binary performs two distinct virtual +0x528 rectangle queries.
        if (!callbacks.intersectsInputRect(c.objectId, inputRect)) continue;
        if (!callbacks.intersectsPlayerRect(c.objectId, playerRect)) continue;
        const double y = callbacks.slopeYPos(c.objectId, inputRect);
        if (!std::isfinite(y)) continue;
        const bool floorTop = callbacks.slopeFloorTop(c.objectId);
        const double ym2 = y - 2.0, yp2 = y + 2.0;
        ++r.qualifyingCandidates;
        const auto floorBranch = [&]() {
            r.bVar6 = true; r.bVar4 = true;
            if (r.bVar5) { r.stoppedEarly = true; return true; }
            return false;
        };
        if (yp2 < hi) {
            if (ym2 <= lo) {
                if (!floorTop) {
                    r.bVar6 = true;
                    if (c.trackedObject && floorBranch()) break;
                    continue;
                }
                if (floorBranch()) break;
                continue;
            }
            r.bVar6 = true;
            if (r.bVar4 && r.bVar5) { r.stoppedEarly = true; break; }
            continue;
        }
        if (!floorTop) {
            if (ym2 <= lo) {
                r.bVar5 = true; r.bVar6 = true;
                if (c.trackedObject && floorBranch()) break;
            } else {
                r.bVar6 = true; r.bVar5 = true;
            }
            if (r.bVar4 && r.bVar5) { r.stoppedEarly = true; break; }
            continue;
        }
        if (c.trackedObject) r.bVar5 = true;
        if (lo < ym2) {
            r.bVar6 = true;
            if (r.bVar4 && r.bVar5) { r.stoppedEarly = true; break; }
            continue;
        }
        if (floorBranch()) break;
    }
    return r;
}

SlopeSupportProbeResult PlayerObjectCollisionResolver::probeSlopeSupport(
    const Aabb& playerCurrent, const Aabb& playerPrevious,
    const std::vector<SlopeSupportCandidate>& candidates,
    const std::function<float(std::uint32_t, const Aabb&)>& slopeYAtPlayer,
    float epsilon) noexcept {
    SlopeSupportProbeResult result{};
    if (!finiteBox(playerCurrent) || !finiteBox(playerPrevious) ||
        !std::isfinite(epsilon) || epsilon < 0.0f || !slopeYAtPlayer) return result;
    for (const auto& candidate : candidates) {
        if (!candidate.modeEligible || !finiteBox(candidate.currentBounds) ||
            !finiteBox(candidate.previousBounds)) continue;
        if (!candidate.currentBounds.overlaps(playerCurrent) ||
            !candidate.previousBounds.overlaps(playerPrevious)) continue;
        const float slopeY=slopeYAtPlayer(candidate.objectId,playerCurrent);
        if (!std::isfinite(slopeY)) continue;
        const bool belowTop = slopeY-epsilon <= playerCurrent.min.y;
        const bool aboveBottom = slopeY+epsilon >= playerCurrent.max.y;
        result.found=true;
        result.floorTop=candidate.slopeFloorTop;
        result.trackedCandidate=candidate.trackedObject;
        result.objectId=candidate.objectId;
        result.slopeY=slopeY;
        // Prefer a candidate whose slope surface lies within the player's
        // vertical span; retain the first source-order candidate otherwise.
        if (belowTop && aboveBottom) break;
    }
    return result;
}

PlayerObjectCollisionResult PlayerObjectCollisionResolver::resolve(
    PlayerObjectCollisionState& state, const PlayerObjectCollisionFrame& frame,
    std::uint32_t objectId, const PlayerObjectCollisionCallbacks& callbacks) noexcept {
    PlayerObjectCollisionResult result{};
    if (!frame.collisionResponseEnabled || !finiteBox(frame.previousPlayerBounds) ||
        !finiteBox(frame.currentPlayerBounds) || !finiteBox(frame.currentObjectBounds) ||
        !finiteBox(frame.previousObjectBounds) || !std::isfinite(frame.deltaSeconds) ||
        frame.deltaSeconds < 0.0f ||
        (frame.gravityDirection != -1.0f && frame.gravityDirection != 1.0f)) return result;

    const auto& p0=frame.previousPlayerBounds;
    const auto& p1=frame.currentPlayerBounds;
    const auto& o0=frame.previousObjectBounds;
    const auto& o1=frame.currentObjectBounds;
    if (overlapX(p1,o1) <= 0.0f || overlapY(p1,o1) <= 0.0f) return result;

    const float objectDy=(o1.min.y-o0.min.y);
    const float relativeDy=(p1.min.y-p0.min.y)-objectDy;
    const float relativeVy=frame.playerVelocity.y -
        (frame.deltaSeconds > 0.0f ? objectDy/frame.deltaSeconds : 0.0f);
    const float g=frame.gravityDirection;

    // The gravity-facing face is the support face. Require a swept crossing
    // of the corresponding object plane, not merely an overlapping AABB.
    const float previousSupport = g < 0.0f ? p0.min.y : p0.max.y;
    const float currentSupport  = g < 0.0f ? p1.min.y : p1.max.y;
    const float objectSupport   = g < 0.0f ? o1.max.y : o1.min.y;
    const bool crossedSupport = g < 0.0f
        ? (previousSupport >= o0.max.y && currentSupport <= objectSupport)
        : (previousSupport <= o0.min.y && currentSupport >= objectSupport);
    const bool movingIntoSupport = g*relativeDy > 0.0f || g*relativeVy > 0.0f;

    const float previousHead = g < 0.0f ? p0.max.y : p0.min.y;
    const float currentHead  = g < 0.0f ? p1.max.y : p1.min.y;
    const float objectHead   = g < 0.0f ? o1.min.y : o1.max.y;
    const bool crossedHead = g < 0.0f
        ? (previousHead <= o0.min.y && currentHead >= objectHead)
        : (previousHead >= o0.max.y && currentHead <= objectHead);

    if (crossedSupport && movingIntoSupport) {
        result.side = ContactSide::Bottom;
        result.resolved = true;
        result.objectDestroyed = frame.objectIsSpecial15 || frame.objectDestroyed;
        state.position.y += objectSupport-currentSupport;
        state.velocity.y = 0.0f;
        state.grounded = true;
        state.headContact = false;
        state.lastGroundObjectId = objectId;
        if (callbacks.reposition) callbacks.reposition(state.position);
        if (callbacks.landed) callbacks.landed(objectId);
        if (callbacks.snapToObject) callbacks.snapToObject(objectId);
    } else if (crossedHead && !movingIntoSupport) {
        result.side = ContactSide::Top;
        result.resolved = true;
        state.position.y += objectHead-currentHead;
        if (g < 0.0f) state.velocity.y = std::min(0.0f,state.velocity.y);
        else state.velocity.y = std::max(0.0f,state.velocity.y);
        state.headContact = true;
        if (callbacks.reposition) callbacks.reposition(state.position);
        if (callbacks.hitHead) callbacks.hitHead(objectId);
    } else if (frame.platformerMode) {
        const float objectDx=o1.min.x-o0.min.x;
        const float relativeDx=(p1.min.x-p0.min.x)-objectDx;
        const bool crossedLeft=p0.max.x<=o0.min.x && p1.max.x>=o1.min.x;
        const bool crossedRight=p0.min.x>=o0.max.x && p1.min.x<=o1.max.x;
        if (crossedLeft && relativeDx>0.0f) {
            result.side=ContactSide::Left; result.resolved=true;
            state.position.x += o1.min.x-p1.max.x;
            state.velocity.x=0.0f; state.leftContact=true;
        } else if (crossedRight && relativeDx<0.0f) {
            result.side=ContactSide::Right; result.resolved=true;
            state.position.x += o1.max.x-p1.min.x;
            state.velocity.x=0.0f; state.rightContact=true;
        }
        if (result.resolved) {
            if (callbacks.reposition) callbacks.reposition(state.position);
            if (callbacks.sideContact) callbacks.sideContact(objectId,result.side);
            if (callbacks.stopDash) callbacks.stopDash();
        }
    }

    if (result.resolved && result.objectDestroyed) {
        if (callbacks.destroyObject) callbacks.destroyObject(objectId);
    }
    if (frame.objectIsHazard && !frame.safeGravityFlip && !frame.safeSpiderFlip &&
        !frame.objectIsSpecial15 && !frame.objectDestroyed) {
        result.hazardTriggered=true;
        state.dead=true;
        if (callbacks.triggerDeath) callbacks.triggerDeath();
    }
    return result;
}
} // namespace falkana::gameplay
