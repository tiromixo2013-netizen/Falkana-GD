#pragma once

#include "axmol/scene/Scene.h"

namespace falkana::engine {

// First original-content render pass: draws catalogued level objects from the
// real GD 2.2081 Level 1 data. It intentionally does not emulate player physics.
class AxmolGdLevelScene final : public ax::Scene {
public:
    bool init() override;
    CREATE_FUNC(AxmolGdLevelScene);
};

} // namespace falkana::engine
