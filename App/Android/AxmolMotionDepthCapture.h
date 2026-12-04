#pragma once

#include "MotionDepthProvider.h"
#include "axmol/scene/Node.h"
#include <cmath>

namespace falkana::engine {

// Axmol scene adapter. Call beginFrame once per rendered frame, then capture
// every visible node that should contribute temporal data.
class AxmolMotionDepthCapture {
public:
    explicit AxmolMotionDepthCapture(renderdata::MotionDepthProvider& provider)
        : _provider(provider) {}

    void beginFrame(std::uint64_t frameId) { _provider.beginFrame(frameId); }

    bool capture(std::uint64_t stableObjectId, const ax::Node& node,
                 const ax::SceneRenderState& renderState) {
        if (stableObjectId == 0 || renderState.getCamera() == nullptr)
            return false;

        const auto size = node.getContentSize();
        const auto anchor = node.getAnchorPoint();
        const ax::Vec3 localCenter(size.width * anchor.x, size.height * anchor.y, 0.0f);

        const auto worldTransform = node.getNodeToWorldTransform();
        ax::Vec3 worldCenter;
        worldTransform.transformPoint(localCenter, &worldCenter);

        const ax::Vec4 clip = renderState.getViewProjectionMatrix() *
                              ax::Vec4(worldCenter.x, worldCenter.y, worldCenter.z, 1.0f);
        if (!std::isfinite(clip.w) || clip.w <= 1.0e-6f)
            return false;

        const float inverseW = 1.0f / clip.w;
        const renderdata::Vec2 ndc{clip.x * inverseW, clip.y * inverseW};
        const float depth = renderState.getDepthInView(worldTransform);
        return _provider.submit(stableObjectId, ndc, depth);
    }

private:
    renderdata::MotionDepthProvider& _provider;
};

} // namespace falkana::engine
