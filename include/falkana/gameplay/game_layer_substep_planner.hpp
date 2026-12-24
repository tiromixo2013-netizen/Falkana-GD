#pragma once

#include "falkana/gameplay/gameplay_constants.hpp"

#include <cstddef>

namespace falkana::gameplay {

struct GameLayerSubstepInputs {
    double modifiedDeltaSeconds{};
    double baseFrameInterval{};
    // Defaults to the value recovered from libcocos2dcpp.so at 0x0099e930.
    double recoveredScaleConstant{kGameLayerSubstepScaleConstant};
    double frameDelta{};
    double normalizedDelta{};
    double movementDelta{};
    bool halvePerStepDeltasForButton{};
};

struct GameLayerSubstepPlan {
    std::size_t count{1};
    double frameDeltaPerStep{};
    double normalizedDeltaPerStep{};
    double movementDeltaPerStep{};
    bool valid{};
};

class GameLayerSubstepPlanner {
public:
    // Original formula: trunc(modifiedDelta * 60 / min(baseInterval, 1) * 4), min 1.
    static GameLayerSubstepPlan plan(const GameLayerSubstepInputs& inputs) noexcept;
};

} // namespace falkana::gameplay
