#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace falkana::renderdata {

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct MotionDepthSample {
    std::uint64_t objectId{0};
    Vec2 motionNdc{};
    float depthView{0.0f};
    bool hasPrevious{false};
};

struct MotionDepthFrame {
    std::uint64_t frameId{0};
    std::vector<MotionDepthSample> samples;
};

// Dense, bounded per-object history. Previous NDC coordinates are quantized
// to two int16 values (8 bytes with the 32-bit rolling frame tag), avoiding
// per-object unordered_map nodes and allocator churn. IDs are stable, dense,
// one-based object indices; configure capacity once from the level object count.
class MotionDepthProvider {
public:
    bool reserveObjects(std::size_t objectCapacity);
    void beginFrame(std::uint64_t frameId);
    bool submit(std::uint64_t objectId, Vec2 currentNdc, float positiveViewDepth);
    const MotionDepthFrame& frame() const noexcept { return _frame; }
    void reset() noexcept;

    std::size_t objectCapacity() const noexcept { return _previous.size(); }
    std::size_t estimatedHistoryBytes() const noexcept {
        return _previous.capacity() * sizeof(Previous);
    }

private:
    struct Previous {
        std::int16_t ndcX{0};
        std::int16_t ndcY{0};
        std::uint32_t frameTag{0xffffffffu};
    };
    static_assert(sizeof(Previous) == 8);

    static std::int16_t quantizeNdc(float value) noexcept;
    static float decodeNdc(std::int16_t value) noexcept;

    MotionDepthFrame _frame;
    std::vector<Previous> _previous;
};

} // namespace falkana::renderdata
