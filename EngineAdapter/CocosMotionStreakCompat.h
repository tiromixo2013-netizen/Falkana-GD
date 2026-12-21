#pragma once

#include "axmol/2d/MotionStreak.h"

namespace falkana::compat {

// Narrow Cocos2d-x -> Axmol boundary for the verified motion-streak texture
// operation in GD 2.2081 PlayerObject::update(float).
//
// The original receiver is the CCMotionStreak instance stored at
// PlayerObject + 1928 (created by CCMotionStreak::create() in setupStreak()).
// Its virtual slot 0x3e8 resolves to
// CCMotionStreak::setTexture(CCTexture2D*) at 0x63f870.
//
// Axmol's MotionStreak implements TextureProtocol::setTexture(Texture2D*).
// The argument must already be an Axmol texture; a Cocos CCTexture2D pointer
// must never be reinterpreted or passed through this boundary.
struct CocosMotionStreakCompat final {
    static void setTexture(ax::MotionStreak& streak, ax::Texture2D* texture) {
        streak.setTexture(texture);
    }
};

} // namespace falkana::compat
