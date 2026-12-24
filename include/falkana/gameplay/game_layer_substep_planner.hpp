#pragma once
#include <cstddef>

namespace falkana::gameplay {

struct GameLayerSubstepInputs {
    double modifiedDeltaSeconds{};
    double baseFrameInterval{};
    double recoveredScaleConstant{};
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
    // Formula follows GJBaseGameLayer::update; unknown binary constant is explicit.
    static GameLayerSubstepPlan plan(const GameLayerSubstepInputs& inputs) noexcept;
};

} // namespace falkana::gameplay
