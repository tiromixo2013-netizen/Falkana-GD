#pragma once

#include "axmol/scene/Scene.h"
#include "GdLevelSpatialIndex.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace falkana::engine {

// Original-content render scene. Owns a persistent spatial index over the
// decoded level so gameplay can query off-screen collision candidates.
class AxmolGdLevelScene final : public ax::Scene {
public:
    bool init() override;
    CREATE_FUNC(AxmolGdLevelScene);

    bool queryCollisionCandidates(double playerWorldX,
                                  double collisionBehind,
                                  double collisionAhead,
                                  std::vector<std::size_t>& output) const;

private:
    std::unique_ptr<gameplay::GdLevelSpatialIndex> _levelSpatialIndex;
};

} // namespace falkana::engine
