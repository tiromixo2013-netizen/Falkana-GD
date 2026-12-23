#pragma once

#include "Gd22SimulationPipeline.h"
#include "Gd22SpawnTriggerAction.h"
#include "Gd22081SpawnTriggerActionAbi.h"

#include <functional>
#include <span>
#include <vector>

namespace falkana::gameplay {

// Adapter for phase 0 (SpawnTriggers). The provider must expose the live
// original-action scalar mirrors for this step; the adapter never fabricates
// queue contents or owns original action objects.
struct Gd22SpawnTriggerPhaseInput final {
    std::span<const Gd22SpawnTriggerActionState> actions;
    // When supplied, raw original action byte views take precedence over mirrors.
    std::span<std::span<std::byte>> originalActionBytes;
};

struct Gd22SpawnTriggerPhaseOutput final {
    std::span<const Gd22SpawnTriggerActionState> steppedActions;
    std::span<const std::size_t> finishedIndices;
    std::size_t finishedCount{0};
};

class Gd22SpawnTriggerPhaseAdapter final {
public:
    using InputProvider = std::function<bool(
        const core::Gd22PhaseContext&, Gd22SpawnTriggerPhaseInput&)>;
    using OutputConsumer = std::function<bool(
        const core::Gd22PhaseContext&, const Gd22SpawnTriggerPhaseOutput&)>;

    bool bind(core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
              InputProvider inputProvider, OutputConsumer outputConsumer);

    bool lastStepValid() const noexcept { return lastStepValid_; }

private:
    void update(const core::Gd22PhaseContext& context);

    InputProvider inputProvider_;
    OutputConsumer outputConsumer_;
    Gd22SpawnTriggerQueueStepResult result_{};
    std::vector<Gd22SpawnTriggerActionState> workingActions_;
    std::vector<std::size_t> finishedIndices_;
    bool lastStepValid_{false};
};

} // namespace falkana::gameplay
