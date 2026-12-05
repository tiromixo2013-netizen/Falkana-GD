#pragma once

#include "axmol/scene/Scene.h"
#include "axmol/2d/Label.h"
#include "axmol/2d/MenuItem.h"
#include "GdLevelSpatialIndex.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace ax { class Texture2D; class Menu; }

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
    ax::MenuItemFont* _settingsItem{nullptr};
    ax::MenuItemFont* _graphicsItem{nullptr};
    ax::MenuItemFont* _graphicsBackItem{nullptr};
    ax::Menu* _settingsMenu{nullptr};
    ax::Menu* _graphicsMenu{nullptr};
    ax::MenuItemLabel* _fpsLimitItem{nullptr};
    ax::MenuItemLabel* _textureFilterItem{nullptr};
    ax::Label* _resolutionInfoLabel{nullptr};
    ax::Label* _graphicsTitleLabel{nullptr};
    std::vector<ax::Texture2D*> _levelTextures;
    int _fpsLimit{60};
    bool _showFps{false};
    bool _textureFilterNearest{false};
    bool _settingsMenuExpanded{false};
    bool _graphicsMenuOpen{false};
    void refreshGraphicsMenu();
    void toggleSettingsMenu();
    void openGraphicsMenu();
    void closeGraphicsMenu();
    void cycleFpsLimit();
    void cycleTextureFilter();
    void toggleFpsDisplay();
};

} // namespace falkana::engine
