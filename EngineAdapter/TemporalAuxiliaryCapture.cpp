#include "TemporalAuxiliaryCapture.h"

namespace falkana::engine {

bool TemporalAuxiliaryCapture::capture(
    const ax::Camera* camera,
    const std::function<bool(bool depthPass)>& prepareMaterials,
    const std::function<void()>& drawScene,
    const std::function<void()>& restoreMaterials) {
    if (!_target.ready() || _target.active() || !prepareMaterials || !drawScene || !restoreMaterials)
        return false;

    _target.beginMotionPass(camera);
    if (!_target.active())
        return false;
    const bool motionReady = prepareMaterials(false);
    if (motionReady)
        drawScene();
    _target.endMotionPass();
    // Restore each Sprite's original ProgramState before the normal game pass
    // resumes. Queued auxiliary commands retain their own ProgramState refs.
    restoreMaterials();
    if (!motionReady)
        return false;

    _target.beginDepthPass(camera);
    if (!_target.active())
        return false;
    const bool depthReady = prepareMaterials(true);
    if (depthReady)
        drawScene();
    _target.endDepthPass();
    restoreMaterials();
    return depthReady;
}

} // namespace falkana::engine
