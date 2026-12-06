#include "Gd22AxmolRuntime.h"
#include "Cocos2dSourceCompat.h"
#include "Gd22RuntimeReadiness.h"

#include <cmath>
#include <new>
#include <utility>

namespace falkana::engine {

Gd22AxmolRuntime* Gd22AxmolRuntime::create() {
    auto* runtime = new (std::nothrow) Gd22AxmolRuntime();
    if (!runtime)
        return nullptr;
    if (!runtime->init()) {
        runtime->release();
        return nullptr;
    }
    runtime->autorelease();
    return runtime;
}

bool Gd22AxmolRuntime::init() {
    if (!ax::Node::init())
        return false;
    scheduleUpdate();
    return true;
}

void Gd22AxmolRuntime::update(float renderDelta) {
    _lastUpdateValid = false;
    if (!std::isfinite(renderDelta) || renderDelta < 0.0f)
        return;
    if (!hasSimulationCallbacks())
        return;

    const double modifiedDelta = _deltaProvider
        ? _deltaProvider(static_cast<double>(renderDelta))
        : static_cast<double>(renderDelta);
    const double timewarp = _timewarpProvider ? _timewarpProvider() : 1.0;

    try {
        _lastPlan = core::Gd22StepPlan::make(modifiedDelta, timewarp);
        const auto readTimewarp = [this]() {
            return _timewarpProvider ? _timewarpProvider() : 1.0;
        };
        core::Gd22SimulationPipeline::runCompleteAdaptive(
            modifiedDelta, timewarp, readTimewarp, _callbacks);
        ++_frameIndex;
        _lastUpdateValid = true;
    } catch (...) {
        // Do not unwind through Axmol's render loop on invalid timing or a
        // callback exception. The caller can observe lastUpdateValid()==false.
        _lastUpdateValid = false;
    }
}

void Gd22AxmolRuntime::setPhaseCallback(
    core::Gd22Phase phase,
    core::Gd22SimulationPipeline::Callback callback) {
    const auto index = static_cast<std::size_t>(phase);
    if (index >= _callbacks.size())
        return;
    _callbacks[index] = std::move(callback);
}

void Gd22AxmolRuntime::clearPhaseCallbacks() {
    for (auto& callback : _callbacks)
        callback = {};
}

bool Gd22AxmolRuntime::hasSimulationCallbacks() const noexcept {
    return core::gd22CheckRuntimeReadiness(_callbacks) ==
           core::Gd22RuntimeReadiness::Ready;
}

} // namespace falkana::engine
