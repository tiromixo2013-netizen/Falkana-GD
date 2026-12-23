#pragma once

#include "Gd22SimulationPipeline.h"
#include "Gd22SpawnTriggerAction.h"

#include <functional>
#include <span>

namespace falkana::gameplay {

// Adapter for phase 0 (SpawnTriggers). The provider must expose the live
// original-action scalar mirrors for this step; the adapter never fabricates
// queue contents or owns original action objects.
struct Gd22SpawnTriggerPhaseInput final {
    std::span<Gd22SpawnTriggerActionState> actions;
    std::span<std::size_t> finishedIndices;
};

struct Gd22SpawnTriggerPhaseOutput final {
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
    bool lastStepValid_{false};
};

} // namespace falkana::gameplay
