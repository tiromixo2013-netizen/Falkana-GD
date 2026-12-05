#pragma once

// Source-level Cocos2d-x compatibility surface for Falkana.
// This is deliberately NOT a binary ABI shim for libcocos2dcpp.so.
// Keep this header at the engine boundary; gameplay/Core must not include it.

#include "axmol/scene/Node.h"
#include "axmol/scene/Scene.h"
#include "axmol/2d/Sprite.h"
#include "axmol/2d/Label.h"
#include "axmol/math/Vec2.h"
#include "axmol/math/Size.h"
#include "axmol/math/Rect.h"

#include <type_traits>

namespace falkana::cocos_compat {

using Node = ax::Node;
using Scene = ax::Scene;
using Sprite = ax::Sprite;
using Label = ax::Label;
using Point = ax::Vec2;
using Size = ax::Size;
using Rect = ax::Rect;

// Explicit factories keep creation routed through Axmol's autorelease/lifetime
// conventions rather than constructing engine objects with C++ new.
inline Node* createNode() { return Node::create(); }
inline Scene* createScene() { return Scene::create(); }
inline Sprite* createSprite(const char* file) { return Sprite::create(file); }
inline Label* createLabel(const char* text, const char* font, float size) {
    return Label::createWithSystemFont(text, font, size);
}

// Cocos-style spelling adapters. These call Axmol directly and do not alter
// update order, physics state, collision decisions, or simulation time.
inline void addChild(Node& parent, Node* child, int zOrder = 0, int tag = -1) {
    parent.addChild(child, zOrder, tag);
}
inline void setPosition(Node& node, float x, float y) {
    node.setPosition(x, y);
}
inline Point getPosition(const Node& node) {
    return node.getPosition();
}
inline void setVisible(Node& node, bool visible) {
    node.setVisible(visible);
}
inline bool isVisible(const Node& node) {
    return node.isVisible();
}

static_assert(std::is_base_of_v<ax::Node, ax::Scene>);
static_assert(std::is_base_of_v<ax::Node, ax::Sprite>);

} // namespace falkana::cocos_compat
