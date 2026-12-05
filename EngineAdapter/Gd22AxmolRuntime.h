#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

#include "axmol/scene/Node.h"
#include "Gd22SimulationPipeline.h"
#include "Gd22StepPlan.h"
#include "MotionDepthProvider.h"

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

    // Render adapters submit post-transform NDC positions and positive
    // view-space depth. This bridge deliberately does not infer depth from
    // 2D z-order or fabricate motion for objects without a previous frame.
    bool reserveMotionDepthObjects(std::size_t objectCapacity) {
        return _motionDepth.reserveObjects(objectCapacity);
    }
    std::size_t motionDepthHistoryBytes() const noexcept {
        return _motionDepth.estimatedHistoryBytes();
    }
    void beginMotionDepthFrame(std::uint64_t renderFrameId) {
        _motionDepth.beginFrame(renderFrameId);
    }
    bool submitMotionDepthSample(std::uint64_t objectId,
                                 renderdata::Vec2 currentNdc,
                                 float positiveViewDepth) {
        return _motionDepth.submit(objectId, currentNdc, positiveViewDepth);
    }
    const renderdata::MotionDepthFrame& motionDepthFrame() const noexcept {
        return _motionDepth.frame();
    }
    void resetMotionDepthHistory() noexcept { _motionDepth.reset(); }

    bool hasSimulationCallbacks() const noexcept;
    std::uint64_t frameIndex() const noexcept { return _frameIndex; }
    const core::Gd22StepPlan& lastStepPlan() const noexcept { return _lastPlan; }
    bool lastUpdateValid() const noexcept { return _lastUpdateValid; }

private:
    core::Gd22SimulationPipeline::PhaseCallbacks _callbacks{};
    DeltaProvider _deltaProvider;
    TimewarpProvider _timewarpProvider;
    renderdata::MotionDepthProvider _motionDepth;
    core::Gd22StepPlan _lastPlan{};
    std::uint64_t _frameIndex{0};
    bool _lastUpdateValid{false};
};

} // namespace falkana::engine
