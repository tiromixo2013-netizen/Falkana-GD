#pragma once

// Explicit source-level adapters for Cocos2d-x 2.2081 calls whose Axmol
// equivalents differ. These are free functions: they do not make ax::Node
// binary-compatible with cocos2d::CCNode or recreate CCArray ownership.

#include "falkana/compat/cocos2d_types.hpp"

#include <vector>

namespace cocos2d::compat {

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
