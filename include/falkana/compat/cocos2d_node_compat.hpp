#pragma once

// Explicit source-level adapters for Cocos2d-x 2.2081 calls whose Axmol
// equivalents differ. These are free functions: they do not make ax::Node
// binary-compatible with cocos2d::CCNode or recreate CCArray ownership.

#include "falkana/compat/cocos2d_types.hpp"

#include <cstdint>
#include <vector>

namespace cocos2d::compat {

// Common Cocos CCNode transform/property calls backed by Axmol's Node API.
inline void setPosition(CCNode& node, const CCPoint& position) {
    node.setPosition(position);
}

inline CCPoint getPosition(const CCNode& node) {
    return node.getPosition();
}

inline void setScale(CCNode& node, float scale) {
    node.setScale(scale);
}

inline void setScale(CCNode& node, float scaleX, float scaleY) {
    node.setScale(scaleX, scaleY);
}

inline float getScale(const CCNode& node) {
    return node.getScale();
}

inline float getScaleX(const CCNode& node) {
    return node.getScaleX();
}

inline float getScaleY(const CCNode& node) {
    return node.getScaleY();
}

inline void setRotation(CCNode& node, float degrees) {
    node.setRotation(degrees);
}

inline float getRotation(const CCNode& node) {
    return node.getRotation();
}

inline void setAnchorPoint(CCNode& node, const CCPoint& anchor) {
    node.setAnchorPoint(anchor);
}

inline CCPoint getAnchorPoint(const CCNode& node) {
    return node.getAnchorPoint();
}

inline void setContentSize(CCNode& node, const CCSize& size) {
    node.setContentSize(size);
}

inline CCSize getContentSize(const CCNode& node) {
    return node.getContentSize();
}

inline void setVisible(CCNode& node, bool visible) {
    node.setVisible(visible);
}

inline bool isVisible(const CCNode& node) {
    return node.isVisible();
}

inline void setOpacity(CCNode& node, std::uint8_t opacity) {
    node.setOpacity(opacity);
}

inline std::uint8_t getOpacity(const CCNode& node) {
    return node.getOpacity();
}

inline void setCascadeOpacityEnabled(CCNode& node, bool enabled) {
    node.setCascadeOpacityEnabled(enabled);
}

inline bool isCascadeOpacityEnabled(const CCNode& node) {
    return node.isCascadeOpacityEnabled();
}

// Coordinate conversion and action/scheduler calls observed in the recovered
// Geometry Dash 2.2081 gameplay/UI decompilation.
inline CCPoint convertToWorldSpace(const CCNode& node, const CCPoint& point) {
    return node.convertToWorldSpace(point);
}

inline CCPoint convertToNodeSpace(const CCNode& node, const CCPoint& point) {
    return node.convertToNodeSpace(point);
}

inline CCAction* runAction(CCNode& node, CCAction* action) {
    return node.runAction(action);
}

inline CCAction* getActionByTag(CCNode& node, int tag) {
    return node.getActionByTag(tag);
}

inline void stopActionByTag(CCNode& node, int tag) {
    node.stopActionByTag(tag);
}

inline void stopAllActions(CCNode& node) {
    node.stopAllActions();
}

inline void scheduleUpdate(CCNode& node) {
    node.scheduleUpdate();
}

inline void sortAllChildren(CCNode& node) {
    node.sortAllChildren();
}

inline void setZOrder(CCNode& node, int zOrder) {
    node.setLocalZOrder(zOrder);
}

inline int getZOrder(const CCNode& node) {
    return node.getLocalZOrder();
}

// Cocos returns a retained/autoreleased CCArray*. Axmol exposes a Vector&.
// Return an owning C++ snapshot so callers cannot accidentally treat the
// Axmol container as a Cocos CCArray or mutate the scene graph through it.
inline std::vector<CCNode*> getChildrenSnapshot(const CCNode& node) {
    const auto& children = node.getChildren();
    return {children.begin(), children.end()};
}

inline unsigned int getChildrenCount(const CCNode& node) {
    const auto count = node.getChildrenCount();
    return count > 0 ? static_cast<unsigned int>(count) : 0U;
}

inline CCNode* getChildByTag(CCNode& node, int tag) {
    for (auto* child : node.getChildren()) {
        if (child && child->getTag() == tag) {
            return child;
        }
    }
    return nullptr;
}

inline void removeChild(CCNode& parent, CCNode* child, bool cleanup = true) {
    if (child) {
        parent.removeChild(child, cleanup);
    }
}

inline void removeChildByTag(CCNode& parent, int tag, bool cleanup = true) {
    parent.removeChildByTag(tag, cleanup);
}

inline void removeAllChildrenWithCleanup(CCNode& parent, bool cleanup) {
    parent.removeAllChildrenWithCleanup(cleanup);
}

inline void removeFromParentAndCleanup(CCNode& node, bool cleanup) {
    node.removeFromParentAndCleanup(cleanup);
}

} // namespace cocos2d::compat

// Deliberately not aliased here:
// - CCNode::setVertexZ/getVertexZ are not blindly mapped to Axmol position-Z.
// - Cocos CCArray* getChildren() is not represented by Axmol Vector<Node*>&.
// - Cocos retain/release/autorelease semantics need a dedicated lifetime layer.
