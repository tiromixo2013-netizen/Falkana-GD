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
// The nested receiver at PlayerObject::update callsite 0x63f7d0 is now
// receiver-proven: PlayerObject +0x880 is GJSpiderSprite; its +0x2d0 member
// is populated by GJRobotSprite::init(int, string) with the CCSprite created
// by CCSprite::createWithTexture (creation at 0x8e3938, member store at
// 0x8e3a70). PlayerObject::update loads that sprite at 0x63f7c0 and invokes
// the CCNode::getPosition slot at 0x63f7d0. Axmol Sprite derives from Node,
// so the existing getPosition(Node&) adapter covers this receiver once the
// sprite is represented by an Axmol Sprite; never pass the original Cocos
// pointer or vtable into Axmol.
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
