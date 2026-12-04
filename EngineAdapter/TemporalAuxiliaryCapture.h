#pragma once

#include <functional>

#include "TemporalAuxiliaryTarget.h"

namespace falkana::engine {

// Runs the same scene traversal twice: once for motion, once for linear depth.
// prepareMaterials(depthPass) must bind/update each visible sprite's per-object
// TemporalAuxiliaryShader state before drawScene queues its render commands.
class TemporalAuxiliaryCapture {
public:
    explicit TemporalAuxiliaryCapture(TemporalAuxiliaryTarget& target) : _target(target) {}

    bool capture(const ax::Camera* camera,
                 const std::function<bool(bool depthPass)>& prepareMaterials,
                 const std::function<void()>& drawScene,
                 const std::function<void()>& restoreMaterials);

private:
    TemporalAuxiliaryTarget& _target;
};

} // namespace falkana::engine
