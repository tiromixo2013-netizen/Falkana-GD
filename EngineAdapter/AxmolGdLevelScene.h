#pragma once

#include "axmol/scene/Scene.h"
#include "axmol/2d/Label.h"
#include "axmol/2d/MenuItem.h"
#include "GdLevelSpatialIndex.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace falkana::engine {

class Gd22AxmolRuntime;

// Original-content render scene. Owns a persistent spatial index over the
// decoded level so gameplay can query off-screen collision candidates.
class AxmolGdLevelScene final : public ax::Scene {
public:
    bool init() override;
    void update(float delta) override;
    CREATE_FUNC(AxmolGdLevelScene);

    Gd22AxmolRuntime* simulationRuntime() const noexcept { return _simulationRuntime; }

    bool queryCollisionCandidates(double playerWorldX,
                                  double collisionBehind,
                                  double collisionAhead,
                                  std::vector<std::size_t>& output) const;

private:
    std::unique_ptr<gameplay::GdLevelSpatialIndex> _levelSpatialIndex;
    Gd22AxmolRuntime* _simulationRuntime{nullptr};
    ax::Label* _renderStatsLabel{nullptr};
    std::size_t _renderedSpriteCount{0};
    ax::MenuItemLabel* _fpsDisplayItem{nullptr};
    ax::MenuItemLabel* _fpsLimitItem{nullptr};
    int _fpsLimit{60};
    bool _showFps{false};
    void refreshGraphicsMenu();
    void cycleFpsLimit();
    void toggleFpsDisplay();
};

} // namespace falkana::engine
