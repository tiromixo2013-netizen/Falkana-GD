#include "AxmolGdSandboxScene.h"

#include "axmol/2d/Menu.h"
#include "axmol/base/Director.h"

#include <algorithm>
#include <string>

namespace falkana::engine {

bool AxmolGdSandboxScene::init() {
    if (!ax::Scene::init())
        return false;

    const auto visible = ax::Director::getInstance()->getVisibleSize();
    const auto origin = ax::Director::getInstance()->getVisibleOrigin();
    const float width = visible.width;
    const float height = visible.height;

    auto title = ax::Label::createWithSystemFont(
        "SANDBOX TESTS  |  simplified simulation", "sans-serif", 15.0f);
    _trackLabel = ax::Label::createWithSystemFont("Track: Jump timing", "sans-serif", 13.0f);
    _hudLabel = ax::Label::createWithSystemFont("", "sans-serif", 11.0f);
    if (!title || !_trackLabel || !_hudLabel)
        return false;
    title->setPosition(origin + ax::Vec2(width * 0.5f, height - 20.0f));
    _trackLabel->setPosition(origin + ax::Vec2(width * 0.5f, height - 42.0f));
    _hudLabel->setAnchorPoint(ax::Vec2(0.0f, 1.0f));
    _hudLabel->setPosition(origin + ax::Vec2(10.0f, height - 60.0f));
    addChild(title);
    addChild(_trackLabel);
    addChild(_hudLabel);

    auto trackJump = ax::MenuItemFont::create("Jump", [this](ax::Object*) {
        selectTrack(gameplay::SandboxTrack::JumpTiming);
    });
    auto trackHazard = ax::MenuItemFont::create("Hazards", [this](ax::Object*) {
        selectTrack(gameplay::SandboxTrack::HazardCollision);
    });
    auto trackPortal = ax::MenuItemFont::create("Gravity", [this](ax::Object*) {
        selectTrack(gameplay::SandboxTrack::GravityPortal);
    });
    auto tracks = ax::Menu::create(trackJump, trackHazard, trackPortal, nullptr);
    if (!trackJump || !trackHazard || !trackPortal || !tracks)
        return false;
    tracks->alignItemsHorizontallyWithPadding(18.0f);
    tracks->setPosition(origin + ax::Vec2(width * 0.5f, 24.0f));
    addChild(tracks);

    _jumpItem = ax::MenuItemFont::create("JUMP / TAP", [this](ax::Object*) { jump(); });
    _resetItem = ax::MenuItemFont::create("RESET", [this](ax::Object*) { resetTrack(); });
    auto actions = ax::Menu::create(_jumpItem, _resetItem, nullptr);
    if (!_jumpItem || !_resetItem || !actions)
        return false;
    actions->alignItemsHorizontallyWithPadding(34.0f);
    actions->setPosition(origin + ax::Vec2(width * 0.5f, 56.0f));
    addChild(actions);

    auto* stage = ax::DrawNode::create();
    _playerDraw = ax::DrawNode::create();
    if (!stage || !_playerDraw)
        return false;
    const float floorY = origin.y + 94.0f;
    stage->drawSegment(ax::Vec2(origin.x + 8.0f, floorY),
                       ax::Vec2(origin.x + width - 8.0f, floorY), 2.0f,
                       ax::Color(0.75f, 0.78f, 0.85f, 1.0f));
    // The hazard and portal are visual markers for their dedicated test tracks.
    const ax::Vec2 spike[3] = {
        ax::Vec2(origin.x + width * 0.43f, floorY),
        ax::Vec2(origin.x + width * 0.47f, floorY + 30.0f),
        ax::Vec2(origin.x + width * 0.51f, floorY)
    };
    stage->drawSolidPoly(spike, 3, ax::Color(1.0f, 0.25f, 0.25f, 1.0f));
    stage->drawSegment(ax::Vec2(origin.x + width * 0.67f, floorY),
                       ax::Vec2(origin.x + width * 0.67f, floorY + 58.0f), 3.0f,
                       ax::Color(0.25f, 0.65f, 1.0f, 1.0f));
    addChild(stage);
    addChild(_playerDraw);

    selectTrack(gameplay::SandboxTrack::JumpTiming);
    scheduleUpdate();
    return true;
}

void AxmolGdSandboxScene::selectTrack(gameplay::SandboxTrack track) {
    _simulation = gameplay::Gd22SandboxSimulation(track);
    _jumpHeld = false;
    if (_trackLabel) {
        const char* name = track == gameplay::SandboxTrack::JumpTiming ? "Jump timing" :
            track == gameplay::SandboxTrack::HazardCollision ? "Hazard collision" : "Gravity portal";
        _trackLabel->setString(std::string("Track: ") + name);
    }
    refreshHud();
}

void AxmolGdSandboxScene::resetTrack() {
    selectTrack(_simulation.track());
}

void AxmolGdSandboxScene::jump() {
    if (_simulation.snapshot().result != gameplay::SandboxResult::Running) {
        resetTrack();
        return;
    }
    _simulation.step(1.0 / 60.0, true);
    _simulation.step(1.0 / 60.0, false);
    refreshHud();
}

void AxmolGdSandboxScene::update(float delta) {
    ax::Scene::update(delta);
    _simulation.step(std::min(delta, 1.0f / 30.0f), false);
    if (delta > 0.0f) {
        _fpsElapsed += delta;
        ++_fpsFrames;
        if (_fpsElapsed >= 0.5) {
            _fpsValue = static_cast<double>(_fpsFrames) / _fpsElapsed;
            _fpsElapsed = 0.0;
            _fpsFrames = 0;
        }
    }

    const auto visible = ax::Director::getInstance()->getVisibleSize();
    const auto origin = ax::Director::getInstance()->getVisibleOrigin();
    const auto& state = _simulation.snapshot();
    const float px = origin.x + 18.0f + static_cast<float>(state.x / 12.0) *
        std::max(1.0f, visible.width - 36.0f);
    const float py = origin.y + 96.0f + static_cast<float>(state.y) * 180.0f;
    _playerDraw->clear();
    _playerDraw->drawSolidRect(ax::Vec2(px - 7.0f, py),
                               ax::Vec2(px + 7.0f, py + 14.0f),
                               ax::Color(1.0f, 0.85f, 0.2f, 1.0f));
    refreshHud();
}

void AxmolGdSandboxScene::refreshHud() {
    if (!_hudLabel)
        return;
    const auto& s = _simulation.snapshot();
    const char* result = s.result == gameplay::SandboxResult::Running ? "RUNNING" :
        s.result == gameplay::SandboxResult::Passed ? "PASSED" : "CRASHED";
    _hudLabel->setString(
        std::string("x=") + std::to_string(s.x).substr(0, 4) +
        "  y=" + std::to_string(s.y).substr(0, 4) +
        "  vy=" + std::to_string(s.verticalVelocity).substr(0, 5) +
        "\ngrounded=" + (s.grounded ? "yes" : "no") +
        "  gravity=" + (s.gravityFlipped ? "flipped" : "normal") +
        "  steps=" + std::to_string(s.steps) + "\nFPS=" + std::to_string(static_cast<int>(_fpsValue)) + "  Result: " + result);
}

} // namespace falkana::engine
