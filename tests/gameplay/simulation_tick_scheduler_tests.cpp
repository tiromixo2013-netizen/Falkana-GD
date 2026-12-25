#include "falkana/gameplay/simulation_tick_scheduler.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using falkana::gameplay::SimulationTickConfig;
using falkana::gameplay::SimulationTickScheduler;

int main() {
    SimulationTickScheduler scheduler({60, 8, 0.25});
    auto plan = scheduler.advance(1.0 / 60.0);
    assert(plan.valid && plan.tickCount == 1);
    assert(std::abs(plan.tickDeltaSeconds - 1.0 / 60.0) < 1.0e-12);
    assert(plan.droppedTimeSeconds == 0.0);

    scheduler.reset();
    plan = scheduler.advance(1.0 / 120.0);
    assert(plan.valid && plan.tickCount == 0);
    plan = scheduler.advance(1.0 / 120.0);
    assert(plan.valid && plan.tickCount == 1);

    scheduler.reset();
    plan = scheduler.advance(1.0);
    assert(plan.valid && plan.tickCount == 8);
    assert(plan.droppedTimeSeconds > 0.0);

    const auto before = scheduler.accumulatedSeconds();
    plan = scheduler.advance(std::numeric_limits<double>::quiet_NaN());
    assert(!plan.valid);
    assert(scheduler.accumulatedSeconds() == before);

    assert(!scheduler.setConfig({0, 8, 0.25}));
    assert(!scheduler.setConfig({60, 0, 0.25}));
    assert(scheduler.setConfig({240, 8, 0.25}));
    scheduler.reset();
    plan = scheduler.advance(1.0 / 240.0);
    assert(plan.valid && plan.tickCount == 1);
    assert(std::abs(plan.tickDeltaSeconds - 1.0 / 240.0) < 1.0e-12);
    return 0;
}
