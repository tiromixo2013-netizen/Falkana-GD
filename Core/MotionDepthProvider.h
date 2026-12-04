#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace falkana::renderdata {

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct MotionDepthSample {
    std::uint64_t objectId{0};
    Vec2 motionNdc{};       // current NDC minus previous NDC
    float depthView{0.0f};  // positive linear view-space depth supplied by camera transform
    bool hasPrevious{false};
};

struct MotionDepthFrame {
    std::uint64_t frameId{0};
    std::vector<MotionDepthSample> samples;
};

// Renderer-independent motion/depth feed for temporal upscalers and frame
// interpolation. The Axmol scene adapter submits each visible object's
// current NDC position and positive view-space depth once per rendered frame.
class MotionDepthProvider {
public:
    void beginFrame(std::uint64_t frameId);
    bool submit(std::uint64_t objectId, Vec2 currentNdc, float positiveViewDepth);
    const MotionDepthFrame& frame() const noexcept { return _frame; }
    void reset() noexcept;

private:
    struct Previous {
        Vec2 ndc{};
        std::uint64_t frameId{0};
    };

    MotionDepthFrame _frame;
    std::unordered_map<std::uint64_t, Previous> _previous;
};

} // namespace falkana::renderdata
