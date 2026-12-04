#include "TemporalAuxiliaryEncoding.h"

#include <cmath>

static bool near(float a, float b, float epsilon) {
    return std::abs(a - b) <= epsilon;
}

int main() {
    using namespace falkana::renderdata;

    {
        const auto p = encodeMotionRGBA8(0.25f, -0.75f);
        float x = 0.0f, y = 0.0f;
        if (!decodeMotionRGBA8(p, x, y)) return 1;
        if (!near(x, 0.25f, 0.0001f) || !near(y, -0.75f, 0.0001f)) return 2;
    }
    {
        const auto p = encodeMotionRGBA8(9.0f, -9.0f);
        float x = 0.0f, y = 0.0f;
        if (!decodeMotionRGBA8(p, x, y)) return 3;
        if (!near(x, 2.0f, 0.0001f) || !near(y, -2.0f, 0.0001f)) return 4;
    }
    {
        const auto p = encodeLinearDepthRGBA8(125.0f, 0.1f, 1000.0f);
        float depth = 0.0f;
        if (!decodeLinearDepthRGBA8(p, 0.1f, 1000.0f, depth)) return 5;
        if (!near(depth, 125.0f, 0.0001f)) return 6;
    }
    {
        const auto invalid = encodeLinearDepthRGBA8(0.0f, 0.1f, 1000.0f);
        float depth = 0.0f;
        if (decodeLinearDepthRGBA8(invalid, 0.1f, 1000.0f, depth)) return 7;
    }
    {
        const auto invalid = encodeLinearDepthRGBA8(2.0f, 2.0f, 1.0f);
        float depth = 0.0f;
        if (decodeLinearDepthRGBA8(invalid, 2.0f, 1.0f, depth)) return 8;
    }
    return 0;
}
