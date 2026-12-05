#pragma once

#include "axmol/scene/Scene.h"
#include "axmol/2d/Label.h"
#include "axmol/2d/DrawNode.h"
#include "Gd22SandboxSimulation.h"
#include <cstdint>

namespace ax { class Menu; class MenuItemFont; }

namespace falkana::engine {

// Visible, touch-operated test scene for the isolated deterministic sandbox.
// It intentionally does not replace the original GD22 gameplay runtime.
class AxmolGdSandboxScene final : public ax::Scene {
public:
    bool init() override;
    void update(float delta) override;
    CREATE_FUNC(AxmolGdSandboxScene);

private:
    void selectTrack(gameplay::SandboxTrack track);
    void resetTrack();
    void jump();
    void refreshHud();

    gameplay::Gd22SandboxSimulation _simulation{gameplay::SandboxTrack::JumpTiming};
    ax::Label* _trackLabel{nullptr};
    ax::Label* _hudLabel{nullptr};
    ax::DrawNode* _playerDraw{nullptr};
    ax::MenuItemFont* _jumpItem{nullptr};
    ax::MenuItemFont* _resetItem{nullptr};
    bool _jumpHeld{false};
    double _fpsElapsed{0.0};
    std::uint32_t _fpsFrames{0};
    double _fpsValue{0.0};
};

} // namespace falkana::engine
