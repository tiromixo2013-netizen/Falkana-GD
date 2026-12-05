#include "MotionDepthProvider.h"

#include <cmath>

static bool near(float a, float b, float epsilon = 0.0001f) {
    return std::abs(a - b) < epsilon;
}

int main() {
    using falkana::renderdata::MotionDepthProvider;
    using falkana::renderdata::Vec2;

    MotionDepthProvider provider;
    if (!provider.reserveObjects(16)) return 1;
    if (provider.objectCapacity() != 16 || provider.estimatedHistoryBytes() < 128) return 2;

    provider.beginFrame(10);
    if (!provider.submit(7, Vec2{0.1f, -0.2f}, 4.0f)) return 3;
    if (provider.frame().samples.size() != 1) return 4;
    if (provider.frame().samples[0].hasPrevious) return 5;
    if (!near(provider.frame().samples[0].depthView, 4.0f)) return 6;

    provider.beginFrame(11);
    if (!provider.submit(7, Vec2{0.35f, 0.1f}, 5.5f)) return 7;
    const auto& moved = provider.frame().samples[0];
    if (!moved.hasPrevious || !near(moved.motionNdc.x, 0.25f) ||
        !near(moved.motionNdc.y, 0.3f) || !near(moved.depthView, 5.5f)) return 8;

    provider.beginFrame(13);
    if (!provider.submit(7, Vec2{0.4f, 0.2f}, 6.0f)) return 9;
    if (provider.frame().samples[0].hasPrevious) return 10;

    if (provider.submit(0, Vec2{}, 1.0f)) return 11;
    if (provider.submit(16, Vec2{}, 1.0f)) return 12;
    if (provider.submit(8, Vec2{}, 0.0f)) return 13;
    if (provider.submit(8, Vec2{NAN, 0.0f}, 1.0f)) return 14;

    provider.reset();
    if (!provider.frame().samples.empty() || provider.objectCapacity() != 0 ||
        provider.estimatedHistoryBytes() != 0) return 15;
    return 0;
}
