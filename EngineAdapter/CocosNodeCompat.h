#pragma once

#include "axmol/scene/Node.h"

namespace falkana::compat {

// Narrow Cocos2d-x -> Axmol boundary for verified CCNode calls.
//
// These adapters intentionally perform a fresh query on every invocation.
// Do not cache the returned transform across original call sites: the 2.2081
// PlayerObject::updateJump body reads CCNode::getPosition() at two distinct
// branches (0x634db8 and 0x635410), and PlayerObject::update reads
// CCNode::getRotation() at 0x63f9f0 and 0x63fa38.
//
// The nested receiver at PlayerObject::update callsite 0x63f7d0 is traced
// through initialization, but its concrete subclass is not yet proven.
// PlayerObject +0x880 is GJSpiderSprite. GJSpiderSprite::init(int) calls
// GJRobotSprite::init(int, string); that routine obtains an object from the
// animation-manager array ([this +0x280] -> [+0x278], objectAtIndex) and
// stores it at GJRobotSprite +0x2d0 (store at 0x8e3a70). The same routine
// invokes CCNode virtual operations on that object. PlayerObject::update
// loads [GJSpiderSprite +0x2d0] at 0x63f7c0 and dispatches CCNode::getPosition
// at 0x63f7d0. This proves a node-compatible receiver and its initialization
// path, but not its exact Cocos subclass. Map it to an Axmol Node only after
// the animation-array element's concrete type and ownership are established;
// never pass the original Cocos pointer or vtable into Axmol.
//
// Cocos CCPoint and Axmol Vec2 are both two-component values. Returning with
// auto copies the Axmol value even if the engine accessor returns a reference.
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
