#pragma once

#include "Gd22ObbCandidate.h"
#include "ObjectCollision.h"

namespace falkana::gameplay {

enum class Gd22CollisionCandidateStatus {
    Rejected,
    DeferredToSpecialObjectPass,
    DeferredToSecondaryObjectPass,
    Accepted,
    IncompleteGeometry
};

enum class Gd22CollisionCandidateReason {
    None,
    UnsupportedObjectType,
    SkipFlags,
    AlreadyActivated,
    BoundsMiss,
    CircleMiss,
    OrientedBoxMiss,
    TouchGate,
    MissingOrientedBox
};

struct Gd22CollisionCandidateInput {
    int objectType{0};
    bool noTouchFlag{false};             // GameObject +0x28a
    bool noCollisionFlag{false};         // GameObject +0x3ba
    bool alreadyActivatedByPlayer{false}; // GameObject vtable +0x5f8
    double objectRadius{0.0};             // GameObject +0x374

    Rect playerBounds{};
    Rect objectBounds{};
    Rect adjustedObjectBounds{};          // GameObject vtable +0x528(2.0f, 2.0f)
    bool circleCollision{false};          // result of playerCircleCollision(...)

    bool hasOrientedBox{false};           // GameObject +0x2e8
    bool layerDisablesCircleObb{false};   // GJBaseGameLayer +0x1b7
    bool hasPlayerObb{false};
    bool hasObjectObb{false};
    Gd22ObbCachedShape playerObb{};
    Gd22ObbCachedShape objectObb{};

    bool canTouchObject{false};           // result of canTouchObject(...)
};

struct Gd22CollisionCandidateResult {
    Gd22CollisionCandidateStatus status{Gd22CollisionCandidateStatus::Rejected};
    Gd22CollisionCandidateReason reason{Gd22CollisionCandidateReason::None};
    bool usedAdjustedBounds{false};
};

// Exact pre-response candidate gate from GJBaseGameLayer::collisionCheckObjects
// (ELF VA 0x0088b734). It does not execute the object-type response switch.
class Gd22CollisionCandidateFilter final {
public:
    static Gd22CollisionCandidateResult evaluate(
        const Gd22CollisionCandidateInput& input) noexcept;
};

} // namespace falkana::gameplay
