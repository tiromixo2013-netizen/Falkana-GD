#include "MotionDepthProvider.h"

#include <cmath>

namespace falkana::renderdata {

void MotionDepthProvider::beginFrame(std::uint64_t frameId) {
    _frame.frameId = frameId;
    _frame.samples.clear();
}

bool MotionDepthProvider::submit(std::uint64_t objectId, Vec2 currentNdc,
                                 float positiveViewDepth) {
    if (objectId == 0 || !std::isfinite(currentNdc.x) ||
        !std::isfinite(currentNdc.y) || !std::isfinite(positiveViewDepth) ||
        positiveViewDepth <= 0.0f) {
        return false;
    }

    MotionDepthSample sample{};
    sample.objectId = objectId;
    sample.depthView = positiveViewDepth;

    const auto it = _previous.find(objectId);
    if (it != _previous.end() && it->second.frameId + 1 == _frame.frameId) {
        sample.motionNdc = {
            currentNdc.x - it->second.ndc.x,
            currentNdc.y - it->second.ndc.y
        };
        sample.hasPrevious = true;
    }

    _frame.samples.push_back(sample);
    _previous[objectId] = Previous{currentNdc, _frame.frameId};
    return true;
}

void MotionDepthProvider::reset() noexcept {
    _frame.samples.clear();
    _frame.frameId = 0;
    _previous.clear();
}

} // namespace falkana::renderdata
