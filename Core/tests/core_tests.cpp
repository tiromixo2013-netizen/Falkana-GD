#include "SimulationClock.h"
#include "RendererBackend.h"

#include <cmath>
#include <iostream>

static bool near(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

int main() {
    using falkana::core::SimulationClock;
    SimulationClock clock(10.0, 8);
    int ticks = 0;
    const auto first = clock.advance(0.25, [&](double dt) {
        if (!near(dt, 0.1)) return;
        ++ticks;
    });
    if (ticks != 2 || first.steps != 2 ||
        !near(first.interpolation, 0.5) || first.droppedSeconds != 0.0) {
        std::cerr << "fixed-step accumulation test failed\n";
        return 1;
    }

    SimulationClock bounded(10.0, 2);
    const auto paused = bounded.advance(2.05, [](double) {});
    if (paused.steps != 2 || !near(paused.droppedSeconds, 1.8) ||
        !near(paused.interpolation, 0.5)) {
        std::cerr << "bounded catch-up test failed\n";
        return 2;
    }

    using namespace falkana::engine;
    RendererCapabilities caps{};
    caps.vulkanCompiled = true;
    caps.vulkanRuntimeAvailable = true;
    caps.vulkanApiVersion = (1u << 22) | (1u << 12);
    if (checkBackend(RendererBackend::Vulkan, caps) != BackendAvailability::Available) {
        std::cerr << "Vulkan 1.1 capability test failed\n";
        return 3;
    }
    caps.openGLESCompiled = true;
    caps.openGLESRuntimeAvailable = true;
    caps.openGLESMajor = 3;
    if (checkBackend(RendererBackend::OpenGLES, caps) != BackendAvailability::Available) {
        std::cerr << "OpenGL ES 3 capability test failed\n";
        return 4;
    }
    return 0;
}
