#pragma once
#include "falkana/gameplay/physics.hpp"
#include <functional>
#include <vector>

namespace falkana::gameplay {

// Typed, engine-independent inputs recovered from collidedWithObjectInternal.
// Coordinates are world-space AABBs; object motion is represented explicitly.
struct PlayerObjectCollisionFrame {
    Aabb previousPlayerBounds{};
    Aabb currentPlayerBounds{};
    Aabb previousObjectBounds{};
    Aabb currentObjectBounds{};
    Vec2 playerVelocity{};
    float deltaSeconds{};
    float gravityDirection{-1.0f}; // -1: floor below; +1: ceiling below in screen coordinates
    bool platformerMode{};
    bool collisionResponseEnabled{true};
    bool objectIsHazard{};
    bool objectIsSpecial15{};
    bool objectDestroyed{};
    bool safeGravityFlip{};
    bool safeSpiderFlip{};
};

struct PlayerObjectCollisionState {
    Vec2 position{};
    Vec2 velocity{};
    bool grounded{};
    bool headContact{};
    bool leftContact{};
    bool rightContact{};
    bool dead{};
    std::uint32_t lastGroundObjectId{};
};

struct PlayerObjectCollisionCallbacks {
    std::function<void(std::uint32_t)> landed;
    std::function<void(std::uint32_t)> hitHead;
    std::function<void(std::uint32_t, ContactSide)> sideContact;
    std::function<void(Vec2)> reposition;
    std::function<void()> stopDash;
    std::function<void(std::uint32_t)> destroyObject;
    std::function<void()> triggerDeath;
    std::function<void(std::uint32_t)> snapToObject;
};

struct SlopeSupportCandidate {
    std::uint32_t objectId{};
    Aabb currentBounds{};
    Aabb previousBounds{};
    bool slopeFloorTop{};
    bool modeEligible{true};
    bool trackedObject{};
};

// Exact independent state accumulated by the support-list loop in
// PlayerObject::collidedWithObjectInternal (ELF VA 0x0062EA78).
struct SlopeSupportTraversalGates {
    bool mode994{};
    std::int32_t signedB48{};
    bool mode988{};
    bool mode989{};
    bool hasMode6E0{};
    bool trackedObjectAvailable{};
};

struct SlopeSupportTraversalCallbacks {
    std::function<bool(std::uint32_t, const Aabb&)> intersectsInputRect;
    std::function<bool(std::uint32_t, const Aabb&)> intersectsPlayerRect;
    std::function<float(std::uint32_t, const Aabb&)> slopeYPos;
    std::function<bool(std::uint32_t)> slopeFloorTop;
};

struct SlopeSupportTraversalResult {
    bool bVar4{};
    bool bVar5{};
    bool bVar6{};
    bool traversalEnabled{};
    bool scanAllCandidates{};
    bool stoppedEarly{};
    std::uint32_t candidatesVisited{};
    std::uint32_t qualifyingCandidates{};
};
struct SlopeSupportProbeResult {
    bool found{};
    bool floorTop{};
    bool trackedCandidate{};
    std::uint32_t objectId{};
    float slopeY{};
};

struct PlayerObjectCollisionResult {
    ContactSide side{ContactSide::None};
    bool resolved{};
    bool hazardTriggered{};
    bool objectDestroyed{};
};

class PlayerObjectCollisionResolver {
public:
    // Swept face-crossing and relative-motion resolver for the ordinary
    // vertical and platformer-side branches. Slope/support-list probing,
    // exact per-mode tolerances and binary field predicates remain explicit
    // follow-up work; they are not approximated here.
    [[nodiscard]] static PlayerObjectCollisionResult resolve(
        PlayerObjectCollisionState&, const PlayerObjectCollisionFrame&,
        std::uint32_t objectId,
        const PlayerObjectCollisionCallbacks& = {}) noexcept;

    [[nodiscard]] static SlopeSupportTraversalResult traverseSlopeSupport(
        const Aabb& inputRect, const Aabb& playerRect,
        const std::vector<SlopeSupportCandidate>& candidates,
        const SlopeSupportTraversalGates& gates,
        const SlopeSupportTraversalCallbacks& callbacks) noexcept;

    // Evidence-based support-list probe; slopeYAtPlayer supplies the engine-specific
    // slopeYPos/slopeFloorTop calculation. This probe is not yet wired into resolve.
    [[nodiscard]] static SlopeSupportProbeResult probeSlopeSupport(
        const Aabb& playerCurrent, const Aabb& playerPrevious,
        const std::vector<SlopeSupportCandidate>& candidates,
        const std::function<float(std::uint32_t, const Aabb&)>& slopeYAtPlayer,
        float epsilon = 2.0f) noexcept;
};

} // namespace falkana::gameplay
