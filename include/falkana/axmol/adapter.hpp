#pragma once

// Falkana's Axmol-native boundary. Gameplay headers must not include Cocos2d-x
// compatibility headers or expose cocos2d::CC* names. Engine objects enter
// gameplay only through this adapter boundary.

#include <axmol/base/Director.h>
#include <axmol/math/Rect.h>
#include <axmol/math/Vec2.h>
#include <axmol/scene/Node.h>
#include <axmol/scene/Scene.h>
#include <axmol/2d/Sprite.h>
#include <axmol/2d/Layer.h>
#include <axmol/2d/Action.h>
#include <axmol/2d/ActionInterval.h>
#include <axmol/2d/ActionInstant.h>
#include <axmol/renderer/Texture2D.h>
#include <axmol/renderer/TextureCache.h>

#include "falkana/gameplay/motion_depth_pipeline.hpp"
#include "falkana/gameplay/play_layer_lifecycle.hpp"
#include "falkana/runtime/worker_pool.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

namespace falkana::axmol_adapter {

// Persistent process-wide workers; the caller thread also participates in batches.
[[nodiscard]] runtime::WorkerPool& workerPool();
[[nodiscard]] std::size_t workerThreadCount() noexcept;
// Axmol binding for the recovered reset tail. The caller supplies the remaining
// game-state reset work; this bridge owns scene-child ordering and section sorting.
[[nodiscard]] gameplay::PlayLayerResetResult finishPlayLayerReset(
    ax::Node& sceneRoot, gameplay::GameObjectSectionIndex& sectionIndex,
    std::function<void()> continueResetAfterSectionSort);
[[nodiscard]] gameplay::MotionDepthFrame prepareMotionDepthFrame(
    std::uint32_t frameIndex, std::uint32_t viewportWidth,
    std::uint32_t viewportHeight,
    const std::vector<gameplay::MotionDepthInput>& snapshots,
    std::size_t minimumParallelCount = 256);

using Point = ax::Vec2;
using Size = ax::Size;
using Rect = ax::Rect;
using Node = ax::Node;
using Scene = ax::Scene;
using Layer = ax::Layer;
using Sprite = ax::Sprite;
using Action = ax::Action;
using FiniteAction = ax::FiniteTimeAction;
using Texture = ax::Texture2D;
using TextureCache = ax::TextureCache;
using Director = ax::Director;

inline Point point(float x, float y) noexcept { return {x, y}; }
inline Size size(float width, float height) noexcept { return {width, height}; }
inline Rect rect(float x, float y, float width, float height) noexcept {
    return {x, y, width, height};
}
inline float length(const Point& value) noexcept { return value.getLength(); }
inline float distance(const Point& a, const Point& b) noexcept {
    return a.getDistance(b);
}
inline Point normalized(const Point& value) noexcept { return value.getNormalized(); }
inline Point componentMultiply(const Point& a, const Point& b) noexcept {
    return {a.x * b.x, a.y * b.y};
}
inline Point clamped(const Point& value, const Point& low,
                     const Point& high) noexcept {
    return {std::clamp(value.x, low.x, high.x),
            std::clamp(value.y, low.y, high.y)};
}

inline void setPosition(Node& node, const Point& value) { node.setPosition(value); }
inline Point position(const Node& node) { return node.getPosition(); }
inline void setScale(Node& node, float value) { node.setScale(value); }
inline void setScale(Node& node, float x, float y) { node.setScale(x, y); }
inline void setRotation(Node& node, float degrees) { node.setRotation(degrees); }
inline float rotation(const Node& node) { return node.getRotation(); }
inline void setVisible(Node& node, bool value) { node.setVisible(value); }
inline bool visible(const Node& node) { return node.isVisible(); }
inline void setOpacity(Node& node, std::uint8_t value) { node.setOpacity(value); }
inline std::uint8_t opacity(const Node& node) { return node.getOpacity(); }
inline Point toWorld(const Node& node, const Point& value) {
    return node.convertToWorldSpace(value);
}
inline Point toLocal(const Node& node, const Point& value) {
    return node.convertToNodeSpace(value);
}
inline Action* run(Node& node, Action* action) { return node.runAction(action); }
inline Action* actionByTag(Node& node, int tag) { return node.getActionByTag(tag); }
inline void stopActionByTag(Node& node, int tag) { node.stopActionByTag(tag); }
inline void stopAll(Node& node) { node.stopAllActions(); }
inline void scheduleUpdate(Node& node) { node.scheduleUpdate(); }
inline void sortChildren(Node& node) { node.sortAllChildren(); }
inline void removeChildByTag(Node& node, int tag, bool cleanup = true) {
    node.removeChildByTag(tag, cleanup);
}
inline void removeAllChildren(Node& node, bool cleanup = true) {
    node.removeAllChildrenWithCleanup(cleanup);
}
inline void setDrawOrder(Node& node, int order) { node.setLocalZOrder(order); }
inline int drawOrder(const Node& node) { return node.getLocalZOrder(); }

// Axmol's child collection is exposed as a borrowed engine container. A
// snapshot is returned when gameplay needs stable iteration across mutations.
inline std::vector<Node*> childrenSnapshot(const Node& node) {
    const auto& children = node.getChildren();
    return {children.begin(), children.end()};
}
inline Node* childByTag(Node& node, int tag) {
    for (auto* child : node.getChildren())
        if (child && child->getTag() == tag) return child;
    return nullptr;
}
inline void detach(Node& node, bool cleanup = true) {
    node.removeFromParentAndCleanup(cleanup);
}

inline Director* director() noexcept { return Director::getInstance(); }
inline Size canvasSize(const Director& value) {
    const auto canvas = value.getCanvasSize();
    return {canvas.x, canvas.y};
}
inline Size pixelCanvasSize(const Director& value) {
    const auto pixels = value.getCanvasSizeInPixels();
    return {pixels.x, pixels.y};
}
inline Size visibleSize(const Director& value) {
    const auto visible = value.getVisibleSize();
    return {visible.x, visible.y};
}
inline Point visibleOrigin(const Director& value) {
    return value.getVisibleOrigin();
}
// Geometry Dash's recovered getScreenRight call is represented as the
// right edge of Axmol's visible rectangle, not a Cocos Director call.
inline float screenRight(const Director& value) {
    const auto origin = value.getVisibleOrigin();
    const auto extent = value.getVisibleSize();
    return origin.x + extent.x;
}

inline FiniteAction* delay(float seconds) {
    return ax::DelayTime::create(seconds);
}
inline Action* scaleTo(float seconds, float x, float y) {
    return ax::ScaleTo::create(seconds, x, y);
}
inline Action* hide() { return ax::Hide::create(); }
inline FiniteAction* callback(std::function<void()> fn) {
    return ax::CallFunc::create(std::move(fn));
}
inline Action* sequence(FiniteAction* first, FiniteAction* second) {
    return ax::Sequence::createWithTwoActions(first, second);
}
inline Sprite* sprite(std::string_view path) { return Sprite::create(path); }
inline Sprite* sprite(Texture* texture) {
    return texture ? Sprite::createWithTexture(texture) : nullptr;
}
inline TextureCache* textureCache() noexcept {
    auto* instance = director();
    return instance ? instance->getTextureCache() : nullptr;
}
inline Texture* loadTexture(TextureCache& cache, std::string_view path,
                            bool mipmaps = false) {
    return cache.addImage(path, mipmaps);
}

} // namespace falkana::axmol_adapter
