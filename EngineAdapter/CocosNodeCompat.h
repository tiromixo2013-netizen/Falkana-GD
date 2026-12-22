#pragma once

#include "axmol/scene/Node.h"

namespace falkana::compat {

// Narrow Cocos2d-x -> Axmol boundary for verified CCNode calls.
//
// These narrow accessors are for already-resolved Axmol shadow nodes only.
// They do not hook or replace original Cocos methods. The original ELF
// confirms CCNode::getPosition() is reference-returning; see
// Gd22CCNodeGetPositionBridge.h for its AArch64-compatible thunk and
// Gd22081CallsiteManifest.h for verified PlayerObject::updateJump call sites.
//
// Correction from instruction-level inspection: PlayerObject::update call
// sites 0x63f9f0 and 0x63fa38 are virtual calls on PlayerObject and a related
// object, not proven CCNode::getRotation calls. Do not use them as rotation
// hook targets. The nested getPosition receiver at 0x63f7d0 is node-compatible
// but its concrete subclass and ownership remain unresolved.
struct CocosNodeCompat final {
    static auto getPosition(ax::Node& node) {
        return node.getPosition();
    }

    static float getRotation(ax::Node& node) {
        return node.getRotation();
    }

    static bool isVisible(const ax::Node& node) {
        return node.isVisible();
    }
};

} // namespace falkana::compat
