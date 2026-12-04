#pragma once

#include <cstdint>
#include <functional>
#include <utility>

#include "axmol/scene/Node.h"
#include "Gd22SimulationPipeline.h"
#include "Gd22StepPlan.h"

namespace falkana::engine {

// Axmol update-loop adapter for the Geometry Dash 2.2 simulation core.
// The game-specific callbacks are deliberately injected: this class does not
// invent or replace RobTop's missing BaseGameLayer/player/object implementation.
class Gd22AxmolRuntime final : public ax::Node {
public:
    using DeltaProvider = std::function<double(double renderDelta)>;
    using TimewarpProvider = std::function<double()>;

    static Gd22AxmolRuntime* create();

    bool init() override;
    void update(float renderDelta) override;

    void setDeltaProvider(DeltaProvider provider) { _deltaProvider = std::move(provider); }
    void setTimewarpProvider(TimewarpProvider provider) { _timewarpProvider = std::move(provider); }
    void setPhaseCallbacks(core::Gd22SimulationPipeline::PhaseCallbacks callbacks) {
        _callbacks = std::move(callbacks);
    }

    void setPhaseCallback(core::Gd22Phase phase,
                          core::Gd22SimulationPipeline::Callback callback);
    void clearPhaseCallbacks();

    bool hasSimulationCallbacks() const noexcept;
    std::uint64_t frameIndex() const noexcept { return _frameIndex; }
    const core::Gd22StepPlan& lastStepPlan() const noexcept { return _lastPlan; }
    bool lastUpdateValid() const noexcept { return _lastUpdateValid; }

private:
    core::Gd22SimulationPipeline::PhaseCallbacks _callbacks{};
    DeltaProvider _deltaProvider;
    TimewarpProvider _timewarpProvider;
    core::Gd22StepPlan _lastPlan{};
    std::uint64_t _frameIndex{0};
    bool _lastUpdateValid{false};
};

} // namespace falkana::engine
