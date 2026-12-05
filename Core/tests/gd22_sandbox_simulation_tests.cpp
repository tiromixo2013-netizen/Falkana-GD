#include "Gd22SandboxSimulation.h"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    {
        Gd22SandboxSimulation simulation(SandboxTrack::JumpTiming);
        simulation.step(1.0 / 60.0, true);
        assert(simulation.snapshot().verticalVelocity > 0.0);
        for (int i = 0; i < 20; ++i)
            simulation.step(1.0 / 60.0, false);
        assert(simulation.snapshot().y > 0.0);
        assert(simulation.snapshot().steps == 21);\n        for (int i = 0; i < 90; ++i)\n            simulation.step(1.0 / 60.0, false);\n        assert(simulation.snapshot().grounded);\n        assert(simulation.snapshot().y == 0.0);
    }
    {
        Gd22SandboxSimulation simulation(SandboxTrack::HazardCollision);
        for (int i = 0; i < 100 && simulation.snapshot().result == SandboxResult::Running; ++i)
            simulation.step(1.0 / 60.0, false);
        assert(simulation.snapshot().result == SandboxResult::Crashed);
    }
    {
        Gd22SandboxSimulation simulation(SandboxTrack::GravityPortal);
        for (int i = 0; i < 240 && simulation.snapshot().result == SandboxResult::Running; ++i)
            simulation.step(1.0 / 60.0, false);
        assert(simulation.snapshot().gravityFlipped);
        assert(simulation.snapshot().result == SandboxResult::Passed);
    }
    return 0;
}
