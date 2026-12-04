#include "MotionDepthProvider.h"

#include <cmath>

static bool near(float a, float b) {
    return std::abs(a - b) < 1e-6f;
}

int main() {
    using falkana::renderdata::MotionDepthProvider;
    using falkana::renderdata::Vec2;

    MotionDepthProvider provider;
    provider.beginFrame(10);
    if (!provider.submit(7, Vec2{0.1f, -0.2f}, 4.0f)) return 1;
    if (provider.frame().samples.size() != 1) return 2;
    if (provider.frame().samples[0].hasPrevious) return 3;
    if (!near(provider.frame().samples[0].depthView, 4.0f)) return 4;

    provider.beginFrame(11);
    if (!provider.submit(7, Vec2{0.35f, 0.1f}, 5.5f)) return 5;
    const auto& moved = provider.frame().samples[0];
    if (!moved.hasPrevious || !near(moved.motionNdc.x, 0.25f) ||
        !near(moved.motionNdc.y, 0.3f) || !near(moved.depthView, 5.5f)) return 6;

    provider.beginFrame(13); // missing frame: history is deliberately invalid
    if (!provider.submit(7, Vec2{0.4f, 0.2f}, 6.0f)) return 7;
    if (provider.frame().samples[0].hasPrevious) return 8;

    if (provider.submit(0, Vec2{}, 1.0f)) return 9;
    if (provider.submit(8, Vec2{}, 0.0f)) return 10;
    if (provider.submit(8, Vec2{NAN, 0.0f}, 1.0f)) return 11;

    provider.reset();
    if (!provider.frame().samples.empty()) return 12;
    return 0;
}
