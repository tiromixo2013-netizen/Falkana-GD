#pragma once
#include "falkana/gameplay/physics.hpp"
#include "falkana/gameplay/game_object_section_index.hpp"
#include <functional>
#include <optional>
#include <cstdint>
#include <cstddef>
#include <vector>

namespace falkana::runtime { class WorkerPool; }

namespace falkana::gameplay {

// Adapter for the recovered GJBaseGameLayer::collisionCheckObjects loop.
// Engine-specific virtual calls (circle tests, object eligibility, touch rules)
// are injected so this module remains independent of Cocos/Axmol.
struct CollisionCandidate {
    CollisionBody body;
    int objectType{};
    bool excludedFlag28a{};
    bool excludedFlag3ba{};
    bool specialRectType19{};
    bool rotatedCollisionFlag{};
    float circleRadius{};
    Obb orientedBounds{};
    // Live Android GameObject* address. Keep separate from body.id (the collision key).
    std::uintptr_t gameObjectPointer{};
    // Signed GameObject +0x3E6, used by PlayerObject::hitGround for landing events.
    // This is distinct from body.id (GameObject +0x384, collision dictionary key).
    std::int16_t groundEventId{};
    // GameObject +0x480 is a signed short; positive values enable testForMoving.
    std::int16_t movingObjectCount{};
    // Snapshot of GameObject::getGroupDisabled() for the deferred pass.
    bool groupDisabled{};
    // Explicit GameObject::m_uniqueID (+0x384) used by section buckets. Never infer it from body.id.
    std::optional<SectionObjectId> sectionObjectId;
    // GameObject +0x680, forwarded unchanged to the layer collision-block callback.
    std::uint32_t collisionBlockKey{};
};

// Exact object-type dispatch families recovered from Android 2.2081
// GJBaseGameLayer::collisionCheckObjects (ELF VA 0x98B734).
enum class CollisionObjectAction : std::uint8_t {
    Ignored, DeferredPrimary, DeferredSecondary, GravityNormal, GravityInverted,
    FlyMode, CubeMode, Bump, GravityBump, Ring, FlipGravityOn, FlipGravityOff,
    RollMode, MiniMode, NormalScale, Trigger, CoinPickup, DualModeOn,
    DualModeOff, Slope, RobotMode, Teleport, SpawnTrigger, SpiderMode,
    TouchObject, ReverseGravity, SpecialRing
};
[[nodiscard]] CollisionObjectAction classifyCollisionObjectType(int objectType) noexcept;

enum class CollisionActivationGuard : std::uint8_t {
    None, CanActivate, CanActivateUnlessEditor, CanActivateUnlessModeTransition,
    TriggerIdNotPreviouslyTriggered, EditorAndTriggerIdNotPreviouslyTriggered
};

// Per-case facts recovered from the original switch. This is deliberately
// metadata, not an engine action: the Axmol adapter must bind each callback.
struct CollisionObjectDispatchInfo {
    CollisionObjectAction action{CollisionObjectAction::Ignored};
    CollisionActivationGuard guard{CollisionActivationGuard::None};
    std::int8_t modeId{-1};
    std::int16_t gameEventId{-1};
    bool capturePortalPosition{};
    bool callPlayerWillSwitchMode{};
    bool playShine{};
    bool activateObject{};
    bool consumeObject{};
    bool destroyObject{};
    bool refreshPlayerBoundsAfter{};
    bool conditionalUniqueCoinPickup{};
    bool transientDualModeFlag{};
};
[[nodiscard]] CollisionObjectDispatchInfo describeCollisionObjectDispatch(int objectType) noexcept;


// Exact narrowphase recovered from GJBaseGameLayer::checkCollisionBlocks (0x0095B57C).
// Candidate traversal and callbacks remain serial and preserve source-vector order.
struct CollisionBlockNarrowphaseCallbacks {
    // Original OBB::overlaps1Way is directional; both directions are required.
    std::function<bool(const Obb&, const Obb&)> overlaps1Way;
    // Mirrors GJBaseGameLayer vtable +0x4B8(param_1 +0x680, candidate +0x680).
    std::function<void(std::uint32_t targetKey, std::uint32_t candidateKey)> onCollisionBlock;
};

// Orchestrates the exact updateCollisionBlocks bucket walk. IDs are resolved
// against one immutable object snapshot; source bucket order is preserved and
// collision callbacks execute serially. The global vector is always last.
struct CollisionBlockSectionScanResult {
    std::size_t sectionsVisited{};
    std::size_t bucketsVisited{};
    std::size_t candidatesResolved{};
    std::size_t callbacksInvoked{};
};
class CollisionBlockSectionScan {
public:
    [[nodiscard]] static CollisionBlockSectionScanResult run(
        const CollisionCandidate& target,
        const GameObjectSectionIndex& sections,
        const std::vector<SectionCoordinate>& orderedSections,
        const std::vector<CollisionCandidate>& objectSnapshot,
        const CollisionBlockNarrowphaseCallbacks& callbacks,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelCount = 256);
    [[nodiscard]] static CollisionBlockSectionScanResult runRectangle(
        const CollisionCandidate& target, const GameObjectSectionIndex& sections,
        Aabb objectRect, float outerScale, float middleScale,
        std::size_t outerSectionCount,
        const std::vector<std::size_t>& middleBucketCounts,
        const std::vector<CollisionCandidate>& objectSnapshot,
        const CollisionBlockNarrowphaseCallbacks& callbacks,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelCount = 256);
    [[nodiscard]] static CollisionBlockSectionScanResult runNearby(
        const CollisionCandidate& target, const GameObjectSectionIndex& sections,
        SectionCoordinate targetSection, std::size_t outerSectionCount,
        const std::vector<std::size_t>& middleBucketCounts,
        const std::vector<CollisionCandidate>& objectSnapshot,
        const CollisionBlockNarrowphaseCallbacks& callbacks,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelCount = 256);
};

class CollisionBlockNarrowphase {
public:
    [[nodiscard]] static std::size_t run(
        const CollisionCandidate& target,
        const std::vector<CollisionCandidate>& candidates,
        const CollisionBlockNarrowphaseCallbacks& callbacks,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelCount = 256);
};

struct CollisionQuery {
    Aabb playerBounds{};
    Obb playerObb{};
    bool rotatedCollisionSetting{};
};

struct CollisionCallbacks {
    std::function<bool(const CollisionCandidate&)> canCollide;
    // Supplies the engine-selected rectangle for every candidate: the adapter chooses
    // GameObject::getObjectRect (+0x520) or the widened type-0x19 getter (+0x528).
    std::function<Aabb(const CollisionCandidate&)> collisionBounds;
    std::function<bool(const CollisionCandidate&)> circleOverlap;
    std::function<bool(const CollisionCandidate&)> canTouch;
    // GameObject types 0 and 0x15 use GJBaseGameLayer queue +0x3200.
    std::function<void(const CollisionCandidate&)> queueDeferred;
    // Types 2 and 0x2F use a distinct queue at +0x3220 and are tested
    // after the immediate-object pass in GJBaseGameLayer::checkCollisions.
    std::function<void(const CollisionCandidate&)> queueDeferredSecondary;
};

// Rectangle-based scan for updateCollisionBlocks when +0x27C != 0.
// Mirrors the recovered 1e7 coordinate cap, per-axis layer scale and +/-1
// section padding. Bucket counts are the actual middle-vector lengths.
[[nodiscard]] std::vector<SectionCoordinate> planRectangleCollisionBlockSections(
    Aabb objectRect, float outerScale, float middleScale,
    std::size_t outerSectionCount,
    const std::vector<std::size_t>& middleBucketCounts);

// Exact nearby-section scan for updateCollisionBlocks when the target uses
// a single section coordinate (+0x27C == 0). The caller supplies each outer
// section's actual middle-bucket count; output is outer-major, middle-ascending.
[[nodiscard]] std::vector<SectionCoordinate> planNearbyCollisionBlockSections(
    SectionCoordinate target, std::size_t outerSectionCount,
    const std::vector<std::size_t>& middleBucketCounts);

class CollisionCandidatePipeline {
public:
    // Type 7 and the two recovered per-object flags are filtered first.
    // Types 0 and 0x15 are deferred into a separate queue in the original.
    [[nodiscard]] static std::vector<const CollisionCandidate*> collect(
        const CollisionQuery&, const std::vector<CollisionCandidate>&,
        const CollisionCallbacks&);
    [[nodiscard]] static std::vector<const CollisionCandidate*> collectSection(
        const CollisionQuery&, GameObjectSectionIndex&, SectionCoordinate,
        SecondarySectionFamily, const std::vector<CollisionCandidate>&, const CollisionCallbacks&);
    // Global secondary vectors (+0x35C8/+0x35E8) retain insertion order; they are
    // deliberately not merged into per-section buckets or unique-ID sorted.
    [[nodiscard]] static std::vector<const CollisionCandidate*> collectGlobalSecondary(
        const CollisionQuery&, const GameObjectSectionIndex&, SecondarySectionFamily,
        const std::vector<CollisionCandidate>&, const CollisionCallbacks&);
    // Mirrors updateCollisionBlocks/checkCollisionBlocks traversal: caller supplies
    // the exact section scan order recovered from the live layer; global blocks
    // are appended afterward and remain a separate source vector.
    [[nodiscard]] static std::vector<const CollisionCandidate*> collectCollisionBlocks(
        const CollisionQuery&, GameObjectSectionIndex&,
        const std::vector<SectionCoordinate>& orderedSections,
        const std::vector<CollisionCandidate>&, const CollisionCallbacks&);
};

// checkCollisions consumes the type-0/type-0x15 deferred list in reverse
// insertion order, refreshing the player's bounds after each accepted object.
// Immediate candidates from collisionCheckObjects are handled during its
// forward source-vector scan and must not pass through this reverse iterator.
struct CollisionDeferredPassCallbacks {
    // Initial PlayerObject moving-collision context: PlayerObject +0x5F0 != 0
    // selects the live +0x648 state. A successful testForMoving clears it.
    bool movingCollisionContextEnabled{};
    float deltaSeconds{};
    std::function<bool(const CollisionCandidate&)> isGroupDisabled;
    std::function<bool(const CollisionCandidate&, float)> testForMoving;
    std::function<bool(const CollisionCandidate&, const CollisionQuery&)> canResolve;
    std::function<void(const CollisionCandidate&)> resolve;
    std::function<void(CollisionQuery&)> refreshPlayerBounds;
};
// Separate forward pass for types 2 and 0x2F (layer queue +0x3220).
// It is not PlayerObject::collidedWithObject and must not share primary-pass ordering.
struct CollisionSecondaryPassCallbacks {
    // Refresh the player's rectangle, then invoke PlayerObject vtable +0x610.
    std::function<void(CollisionQuery&)> preparePlayerCollision;
    std::function<bool(const CollisionCandidate&)> isGroupDisabled;
    std::function<Aabb(const CollisionCandidate&)> objectBounds;
    std::function<bool(const CollisionCandidate&)> circleOverlap;
    std::function<bool(const CollisionCandidate&, const CollisionQuery&)> orientedOverlap;
    std::function<void(const CollisionCandidate&)> onLayerCollision;
    std::function<void(bool)> postCollision; // PlayerObject::postCollision(..., layer +0x3778)
};
struct CollisionSecondaryPassResult {
    std::size_t examined{};
    bool collisionDetected{};
    bool layerCallbackInvoked{};
    bool postCollisionInvoked{};
};
class CollisionSecondaryObjectPass {
public:
    [[nodiscard]] static CollisionSecondaryPassResult run(
        CollisionQuery query, const std::vector<CollisionCandidate>& deferredObjects,
        bool returnCollision, bool postCollisionFlag,
        const CollisionSecondaryPassCallbacks& callbacks);
};

struct CollisionDeferredPassResult {
    std::size_t collected{};
    std::size_t resolved{};
    bool movingCollisionContextRemaining{};
};
class CollisionDeferredObjectPass {
public:
    [[nodiscard]] static CollisionDeferredPassResult run(
        CollisionQuery query, const std::vector<CollisionCandidate>& deferredObjects,
        const CollisionDeferredPassCallbacks& passCallbacks);
};

enum class PlayerCollisionDirection : std::uint8_t { Top, Bottom, Left, Right };

// Reconstructed PlayerObject::updateCollide and its four directional helpers.
// Geometry is supplied from getObjectRect()/getPosition(); object identity is
// kept separate from the collision dictionary key used by CollisionCandidate.
struct PlayerCollisionContactInput {
    float playerX{};
    float playerY{};
    float rectWidth{};
    float rectHeight{};
    int flipMod{1};
    bool upsideDown{};
    int objectUniqueId{};
    std::uintptr_t objectPointer{};
};
struct PlayerCollisionContactState {
    int uniqueId{};
    float collidedTopMinY{};
    float collidedBottomMaxY{};
    float collidedLeftMaxX{};
    float collidedRightMinX{};
    std::uintptr_t collidingWithLeft{};
    std::uintptr_t collidingWithRight{};
};
struct PlayerCollisionContactCallbacks {
    std::function<void(PlayerCollisionDirection, int uniqueId)> storeCollision;
};
class PlayerCollisionContactSystem {
public:
    static void update(PlayerCollisionContactState&,
                       const PlayerCollisionContactInput&,
                       PlayerCollisionDirection,
                       const PlayerCollisionContactCallbacks&) noexcept;
};

struct GroundContactState {
    std::int32_t lastGroundEventId{};
    bool hasGroundObject{};
    bool fieldAe9{};
    bool fieldAf8{};
    bool field9e4{};
    bool fieldA01{};
    bool field7c8{};
    int fieldAac{};
    double verticalVelocity{};
    int flipMod{1};
    bool field999{};
    double field9e8{};
    double fieldA70{};
    bool gameLayerPresent{true};
    bool field994{};
    float movingGroundY{}; // PlayerObject +0xC34
    float playerY{};
};
// Engine-neutral landing presentation facts. These are explicit adapter inputs,
// not guessed PlayerObject offsets; Axmol owns the concrete particle/animation calls.
struct GroundContactPresentationInput {
    bool notFlipped{};
    bool onGround2{};
    bool levelFlipping{};
    bool hidden{};
    bool isDart{};
    bool justPlacedStreak{};
    bool dashing{};
    bool robotMode{};
    bool spiderMode{};
    bool ballMode{};
    bool ballRotationActive{};
    bool flying{};
    bool onSlope{};
    bool wasOnSlope{};
    bool checkpointRequested{};
    float rotationDegrees{};
};
struct GroundContactPresentationCallbacks {
    std::function<void()> toggleLandParticleSelection;
    std::function<void()> emitLandParticles;
    std::function<void()> placeStreakPoint;
    std::function<void()> runRobotLandingAnimation;
    std::function<void()> runSpiderLandingAnimation;
    std::function<void()> stopBallRotation;
    std::function<void()> runBallRotation;
    std::function<void()> stopPlayerRotation;
    std::function<void()> saveLastGroundedPosition;
    std::function<void()> deactivateStreak;
    std::function<void()> allowCheckpoint;
};
// Replays the presentation/checkpoint tail observed in the 2.2081 hitGround
// reference. All engine-specific operations are callbacks and execute in source order.
class GroundContactPresentationSystem {
public:
    static void run(const GroundContactPresentationInput&,
                    const GroundContactPresentationCallbacks&) noexcept;
};

struct GroundContactCallbacks {
    // Mirrors the original playerIsFalling(-14/-8/-4/-1) checks and gameEventTriggered.
    std::function<bool(float)> playerIsFalling;
    std::function<void(int eventId, std::int32_t eventMaterial)> gameEventTriggered;
};
// Reconstructs the top-level ordering of GJBaseGameLayer::checkCollisions.
// The callbacks are engine adapters for boundary geometry and the immediate
// collisionCheckObjects bucket scan; the two deferred passes remain native.
enum class BoundaryContactFlow : std::uint8_t { Continue, ReturnEarly };
struct LowerBoundaryContactInput {
    bool crossed{};
    bool invertedGravity{}; // PlayerObject +0x997
    bool groundSuppressed{}; // PlayerObject +0x9F4
    bool safeFlip{}; // result of PlayerObject::isSafeFlip
    float playerX{};
    float boundaryY{}; // computed fVar39 in checkCollisions
};
struct LowerBoundaryContactCallbacks {
    std::function<void(float x, float y)> setPlayerPosition;
    std::function<void(bool safeFlip)> hitGround;
    std::function<void(int collideMode, int secondary)> updateCollide;
    std::function<void()> clearField9e4;
};
struct PortalBoundaryGeometryInput {
    float playerHeight{};       // PlayerObject +0xA80
    float playerScale{1.0f};    // PlayerObject +0x9C8
    float maxPortalY{};         // getMaxPortalY()
    float minPortalY{};         // getMinPortalY()
    float layerMaxPortalY{};    // GJBaseGameLayer +0x784
    float baseGroundOffset{};   // DAT_009958E4, supplied from verified binary constant
};
struct PortalBoundaryGeometry {
    float halfPlayerHeight{};
    float scaleCorrection{};
    float lowerGroundY{};
    float maximumHeadY{};
    float minimumGroundY{};
    float portalSpan{};
};
// Exact scalar geometry expressions recovered from checkCollisions at 0x994970.
// Portal limit accessors and DAT_009958E4 remain adapter inputs until their
// standalone function bodies/constants are independently recovered.
[[nodiscard]] PortalBoundaryGeometry derivePortalBoundaryGeometry(
    const PortalBoundaryGeometryInput&) noexcept;

enum class PortalBoundarySide : std::uint8_t { Maximum, Minimum };
struct PortalBoundaryContactInput {
    PortalBoundarySide side{PortalBoundarySide::Maximum};
    bool crossed{};
    bool destroyFromHitHead{};
    bool invertedGravity{}; // PlayerObject +0x997
    bool safeHeadTest{};
    bool canStickToGround{};
    float portalSpan{}; // getMaxPortalY - (layer +0x784), preserve sign
    bool specialGroundReferencePresent{}; // PlayerObject +0x991 && +0x95D
    bool groundHeightsDiffer{}; // layer +0x1A8 != +0x1AC
    bool dualOrSpecialState{}; // PlayerObject +0x991 || +0x99C
    float playerX{};
    float boundaryY{};
    double velocityBefore{};
    double velocityAfterPosition{};
};
struct PortalBoundaryContactCallbacks {
    std::function<void(float x, float y)> setPlayerPosition;
    std::function<void(bool safeFlip)> hitGround;
    std::function<void()> pushDown;
    std::function<void(int collideMode, int secondary)> updateCollide;
    std::function<void(double)> setYVelocity;
    std::function<void()> clearHeadTestFlag;
};
// Replays the max/min portal-boundary response after the adapter has evaluated
// the original virtual predicates and geometric comparisons. Callback order,
// velocity restoration predicates, and early-return branches mirror 0x994970.
class PortalBoundaryContactSystem {
public:
    [[nodiscard]] static BoundaryContactFlow resolve(
        const PortalBoundaryContactInput&, const PortalBoundaryContactCallbacks&);
};

class BoundaryContactSystem {
public:
    // Implements the first lower-boundary branch in checkCollisions:
    // normal gravity lands unless +0x9F4 suppresses it; inverted gravity
    // uses isSafeFlip and returns from checkCollisions after a safe landing.
    [[nodiscard]] static BoundaryContactFlow resolveLowerBoundary(
        const LowerBoundaryContactInput&, const LowerBoundaryContactCallbacks&);
};

struct CheckCollisionsCallbacks {
    std::function<void()> preCollision;
    // true means the original routine takes an early return from a boundary hit.
    std::function<bool(CollisionQuery&)> resolveBoundaryContacts;
    // collisionCheckObjects is called for each bucket; its own return is not
    // propagated by checkCollisions, so this stage cannot short-circuit.
    std::function<void(CollisionQuery&)> scanImmediateBuckets;
    std::function<CollisionDeferredPassResult(CollisionQuery&)> runPrimaryDeferred;
    std::function<void()> removePlacedCheckpoint;
    std::function<CollisionSecondaryPassResult(CollisionQuery&)> runSecondaryDeferred;
};
struct CheckCollisionsResult {
    bool returnedEarly{};
    bool collisionDetected{};
    bool primaryPassInvoked{};
    bool secondaryPassInvoked{};
    bool checkpointRemoved{};
};
class CheckCollisionsPipeline {
public:
    [[nodiscard]] static CheckCollisionsResult run(
        CollisionQuery& query, const CheckCollisionsCallbacks& callbacks);
};

class GroundContactSystem {
public:
    // param2 is the original hitGround bool; it controls the flip/landing state.
    static void hit(GroundContactState&, const CollisionCandidate* object,
                    bool param2, const GroundContactCallbacks& callbacks = {}) noexcept;
    // Boundary contacts have no GameObject pointer in checkCollisions; route
    // them through the same observed landing-state/event adapter with object=null.
    static void hitBoundary(GroundContactState&, bool safeFlip,
                            const GroundContactCallbacks& callbacks = {}) noexcept;
};
} // namespace falkana::gameplay
