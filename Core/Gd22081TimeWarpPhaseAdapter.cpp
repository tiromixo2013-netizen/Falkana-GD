#include "Gd22081TimeWarpPhaseAdapter.h"

#include <utility>

namespace falkana::gameplay {

bool Gd22081TimeWarpPhaseAdapter::bind(
    core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
    InputProvider inputProvider,
    OutputConsumer outputConsumer) {
    if (!inputProvider || !outputConsumer)
        return false;
    inputProvider_ = std::move(inputProvider);
    outputConsumer_ = std::move(outputConsumer);
    callbacks[static_cast<std::size_t>(core::Gd22Phase::TimeModifications)] =
        [this](const core::Gd22PhaseContext& context) { update(context); };
    return true;
}

void Gd22081TimeWarpPhaseAdapter::update(
    const core::Gd22PhaseContext& context) {
    lastStepValid_ = false;
    gd22081::abi::GJBaseGameLayerMutableBytes layer;
    float requestedTimewarp = 0.0f;
    if (!inputProvider_(context, layer, requestedTimewarp))
        return;

    gd22081::abi::Gd22081TimeWarpResult candidate{};
    if (!gd22081::abi::Gd22081TimeWarpStateAdapter::apply(
            layer, requestedTimewarp, candidate))
        return;

    // The consumer handles the original virtual callback when the verified
    // function's unity-timewarp branch requests it. Do not guess its vtable slot.
    if (!outputConsumer_(context, candidate))
        return;
    lastResult_ = candidate;
    lastStepValid_ = true;
}

} // namespace falkana::gameplay
