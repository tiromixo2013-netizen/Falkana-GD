#include "MotionDepthProvider.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace falkana::renderdata {
namespace {
constexpr float kNdcLimit = 2.0f;
constexpr float kNdcScale = 32767.0f / kNdcLimit;
constexpr std::uint32_t kInvalidFrame = 0xffffffffu;
}

bool MotionDepthProvider::reserveObjects(std::size_t objectCapacity) {
    try {
        _previous.assign(objectCapacity, Previous{0, 0, kInvalidFrame});
        _frame.samples.clear();
        _frame.samples.reserve(objectCapacity);
        return true;
    } catch (...) {
        _previous.clear();
        _frame.samples.clear();
        return false;
    }
}

std::int16_t MotionDepthProvider::quantizeNdc(float value) noexcept {
    const float clamped = std::clamp(value, -kNdcLimit, kNdcLimit);
    return static_cast<std::int16_t>(std::lround(clamped * kNdcScale));
}

float MotionDepthProvider::decodeNdc(std::int16_t value) noexcept {
    return static_cast<float>(value) / kNdcScale;
}

void MotionDepthProvider::beginFrame(std::uint64_t frameId) {
    _frame.frameId = frameId;
    _frame.samples.clear();
}

bool MotionDepthProvider::submit(std::uint64_t objectId, Vec2 currentNdc,
                                 float positiveViewDepth) {
    if (objectId == 0 || objectId >= _previous.size() ||
        !std::isfinite(currentNdc.x) || !std::isfinite(currentNdc.y) ||
        !std::isfinite(positiveViewDepth) || positiveViewDepth <= 0.0f) {
        return false;
    }

    MotionDepthSample sample{};
    sample.objectId = objectId;
    sample.depthView = positiveViewDepth;

    auto& previous = _previous[static_cast<std::size_t>(objectId)];
    const auto frameTag = static_cast<std::uint32_t>(_frame.frameId);
    if (previous.frameTag != kInvalidFrame &&
        static_cast<std::uint32_t>(previous.frameTag + 1u) == frameTag) {
        sample.motionNdc = {
            currentNdc.x - decodeNdc(previous.ndcX),
            currentNdc.y - decodeNdc(previous.ndcY)
        };
        sample.hasPrevious = true;
    }

    _frame.samples.push_back(sample);
    previous = Previous{quantizeNdc(currentNdc.x), quantizeNdc(currentNdc.y), frameTag};
    return true;
}

void MotionDepthProvider::reset() noexcept {
    _frame.samples.clear();
    _frame.frameId = 0;
    std::vector<Previous>().swap(_previous);
    std::vector<MotionDepthSample>().swap(_frame.samples);
}

} // namespace falkana::renderdata
