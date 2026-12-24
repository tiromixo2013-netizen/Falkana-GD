#pragma once

#include "Gd22081TimeWarpStateAdapter.h"
#include "Gd22SimulationPipeline.h"

#include <functional>

namespace falkana::gameplay {

// Connects the verified 2.2081 updateTimeWarp scalar port to the exact
// TimeModifications phase. Providers must supply a live, identity-checked
// original GJBaseGameLayer byte view; this adapter never fabricates one.
class Gd22081TimeWarpPhaseAdapter final {
public:
    using InputProvider = std::function<bool(
        const core::Gd22PhaseContext&,
        gd22081::abi::GJBaseGameLayerMutableBytes&,
        float&)>;
    using OutputConsumer = std::function<bool(
        const core::Gd22PhaseContext&,
        const gd22081::abi::Gd22081TimeWarpResult&)>;

    bool bind(core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
              InputProvider inputProvider,
              OutputConsumer outputConsumer);

    bool lastStepValid() const noexcept { return lastStepValid_; }

    const gd22081::abi::Gd22081TimeWarpResult& lastResult() const noexcept {
        return lastResult_;
    }

private:
    void update(const core::Gd22PhaseContext& context);

    InputProvider inputProvider_;
    OutputConsumer outputConsumer_;
    gd22081::abi::Gd22081TimeWarpResult lastResult_{};
    bool lastStepValid_{false};
};

} // namespace falkana::gameplay
