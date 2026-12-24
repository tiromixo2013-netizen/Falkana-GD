#pragma once

#include "Gd22CollisionCandidateFilter.h"
#include "Gd22SlopePreCollision.h"
#include "GdLevelSpatialIndex.h"
#include "Gd22SimulationPipeline.h"
#include "TriggerDispatcher.h"

#include <functional>
#include <optional>
#include <vector>

namespace falkana::gameplay {

// Per-step data decoded by the BaseGameLayer object adapter. Geometry and
// source flags must come from the actual level objects/player; this processor
// never invents bounds or calls an unverified RobTop virtual method.
struct Gd22CollisionFrameInput final {
    // Legacy prebuilt candidate list. When spatialIndex is null this path is used.
    std::vector<Gd22CollisionCandidateInput> candidates;
    std::vector<TriggerCandidate> triggers;

    // Optional bridge from the immutable level index to this collision phase.
    // candidateAtObjectIndex decodes only objects selected by the local sweep.
    const GdLevelSpatialIndex* spatialIndex{nullptr};
    Rect playerBounds{};
    double sweepDeltaX{0.0};
    double broadPhasePadding{0.0};
    double maxObjectReach{0.0};
    std::function<bool(std::size_t, Gd22CollisionCandidateInput&)>
        candidateAtObjectIndex;
    std::function<bool(std::size_t, std::optional<TriggerCandidate>&)>
        triggerAtObjectIndex;
    // Optional verified slope geometry provider; only accepted slope objects are queried.
    std::function<bool(std::size_t, Gd22SlopePreCollisionInput&)>
        slopePreCollisionAtObjectIndex;
};

struct Gd22CollisionFrameOutput final {
    std::vector<std::size_t> acceptedCandidateIndices;
    std::vector<std::size_t> deferredCandidateIndices;
    std::vector<std::size_t> secondaryPassCandidateIndices;
    // Accepted slope objects require the native collidedWithSlope response path.
    // This list routes them separately; it does not implement that response.
    std::vector<std::size_t> slopeResponseCandidateIndices;
    struct SlopePreCollisionRecord final {
        std::size_t objectIndex{0};
        Gd22SlopePreCollisionResult result{};
    };
    std::vector<SlopePreCollisionRecord> slopePreCollisionResults;
    std::vector<TriggerDispatch> orderedTriggers;
    std::vector<Gd22CollisionCandidateResult> candidateResults;
    // Source-level object indices in spatial mode; legacy candidate indices otherwise.
    std::vector<std::size_t> evaluatedObjectIndices;
};

class Gd22CollisionPhaseAdapter final {
public:
    using InputProvider = std::function<bool(
        const core::Gd22PhaseContext&, Gd22CollisionFrameInput&)>;
    using OutputConsumer = std::function<bool(
        const core::Gd22PhaseContext&, const Gd22CollisionFrameOutput&)>;

    explicit Gd22CollisionPhaseAdapter(
        std::vector<ActivationRecord>& activationRecords) noexcept
        : activationRecords_(activationRecords) {}

    // Binds two real pipeline points:
    // phase 2 resets per-step collision output; phase 7 evaluates object
    // candidates and produces stage-ordered trigger dispatches.
    // The other 13 callbacks remain untouched and must be supplied by their
    // corresponding gameplay systems before runComplete() can succeed.
    bool bind(core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
              InputProvider inputProvider,
              OutputConsumer outputConsumer);

    bool lastStepValid() const noexcept { return lastStepValid_; }

    const Gd22CollisionFrameOutput& lastOutput() const noexcept {
        return output_;
    }

private:
    void resetStep();
    void processCollisions(const core::Gd22PhaseContext& context);

    std::vector<ActivationRecord>& activationRecords_;
    InputProvider inputProvider_;
    OutputConsumer outputConsumer_;
    Gd22CollisionFrameOutput output_{};
    bool providerFailed_{false};
    bool lastStepValid_{false};
};

} // namespace falkana::gameplay
