#pragma once

#include "Gd22CollisionCandidateFilter.h"
#include "Gd22SimulationPipeline.h"
#include "TriggerDispatcher.h"

#include <functional>
#include <vector>

namespace falkana::gameplay {

// Per-step data decoded by the BaseGameLayer object adapter. Geometry and
// source flags must come from the actual level objects/player; this processor
// never invents bounds or calls an unverified RobTop virtual method.
struct Gd22CollisionFrameInput final {
    std::vector<Gd22CollisionCandidateInput> candidates;
    std::vector<TriggerCandidate> triggers;
};

struct Gd22CollisionFrameOutput final {
    std::vector<std::size_t> acceptedCandidateIndices;
    std::vector<std::size_t> deferredCandidateIndices;
    std::vector<TriggerDispatch> orderedTriggers;
    std::vector<Gd22CollisionCandidateResult> candidateResults;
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
};

} // namespace falkana::gameplay
