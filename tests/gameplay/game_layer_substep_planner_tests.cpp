#include "falkana/gameplay/game_layer_substep_planner.hpp"
#include <cassert>
#include <cmath>
#include <limits>

using namespace falkana::gameplay;

int main() {
    // The default must use the original binary's recovered double at 0x0099e930.
    GameLayerSubstepInputs original;
    original.modifiedDeltaSeconds = 0.5;
    original.baseFrameInterval = 0.5;
    original.frameDelta = 0.5;
    original.normalizedDelta = 2.0;
    original.movementDelta = 6.0;
    auto originalPlan = GameLayerSubstepPlanner::plan(original);
    assert(original.recoveredScaleConstant == 60.0);
    assert(originalPlan.valid && originalPlan.count == 240);
    assert(std::abs(originalPlan.frameDeltaPerStep - (0.5 / 240.0)) < 1e-12);

    GameLayerSubstepInputs in;
    in.modifiedDeltaSeconds = 0.5;
    in.baseFrameInterval = 0.5;
    in.recoveredScaleConstant = 1.0;
    in.frameDelta = 0.5;
    in.normalizedDelta = 2.0;
    in.movementDelta = 6.0;

    auto p = GameLayerSubstepPlanner::plan(in);
    assert(p.valid && p.count == 4);
    assert(std::abs(p.frameDeltaPerStep - 0.125) < 1e-12);
    assert(std::abs(p.normalizedDeltaPerStep - 0.5) < 1e-12);
    assert(std::abs(p.movementDeltaPerStep - 1.5) < 1e-12);

    in.modifiedDeltaSeconds = 0.1; // truncates below one; minimum is one
    p = GameLayerSubstepPlanner::plan(in);
    assert(p.valid && p.count == 1);

    in.modifiedDeltaSeconds = 0.5;
    in.halvePerStepDeltasForButton = true;
    p = GameLayerSubstepPlanner::plan(in);
    assert(p.valid && p.count == 4);
    assert(std::abs(p.frameDeltaPerStep - 0.0625) < 1e-12);
    assert(std::abs(p.normalizedDeltaPerStep - 0.25) < 1e-12);
    assert(std::abs(p.movementDeltaPerStep - 0.75) < 1e-12);

    in.baseFrameInterval = 2.0; // denominator is min(interval, 1)
    in.halvePerStepDeltasForButton = false;
    p = GameLayerSubstepPlanner::plan(in);
    assert(p.valid && p.count == 2);

    in.baseFrameInterval = 0.0;
    assert(!GameLayerSubstepPlanner::plan(in).valid);
    in.baseFrameInterval = 0.5;
    in.recoveredScaleConstant = std::numeric_limits<double>::quiet_NaN();
    assert(!GameLayerSubstepPlanner::plan(in).valid);
    in.recoveredScaleConstant = 1.0;
    in.modifiedDeltaSeconds = 1.0e10; // original substep conversion passes through signed int32
    assert(!GameLayerSubstepPlanner::plan(in).valid);
}
