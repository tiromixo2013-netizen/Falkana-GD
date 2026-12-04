#include "TemporalAuxiliaryCapture.h"

namespace falkana::engine {

bool TemporalAuxiliaryCapture::capture(
    const ax::Camera* camera,
    const std::function<bool(bool depthPass)>& prepareMaterials,
    const std::function<void()>& drawScene) {
    if (!_target.ready() || _target.active() || !prepareMaterials || !drawScene)
        return false;

    _target.beginMotionPass(camera);
    if (!_target.active())
        return false;
    const bool motionReady = prepareMaterials(false);
    if (motionReady)
        drawScene();
    _target.endMotionPass();
    if (!motionReady)
        return false;

    _target.beginDepthPass(camera);
    if (!_target.active())
        return false;
    const bool depthReady = prepareMaterials(true);
    if (depthReady)
        drawScene();
    _target.endDepthPass();
    return depthReady;
}

} // namespace falkana::engine
