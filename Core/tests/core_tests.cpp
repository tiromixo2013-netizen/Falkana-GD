#include "SimulationClock.h"

#include <cassert>
#include <cmath>

int main() {
    using falkana::core::SimulationClock;
    SimulationClock clock(10.0, 8);
    int ticks = 0;
    const auto first = clock.advance(0.25, [&](double dt) {
        assert(std::abs(dt - 0.1) < 1e-12);
        ++ticks;
    });
    assert(ticks == 2);
    assert(first.steps == 2);
    assert(std::abs(first.interpolation - 0.5) < 1e-12);
    assert(first.droppedSeconds == 0.0);

    SimulationClock bounded(10.0, 2);
    const auto paused = bounded.advance(2.05, [](double) {});
    assert(paused.steps == 2);
    assert(std::abs(paused.droppedSeconds - 1.8) < 1e-9);
    assert(std::abs(paused.interpolation - 0.5) < 1e-9);
    return 0;
}
