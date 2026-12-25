#pragma once

// Phase-1 Cocos2d-x source compatibility names backed by real Axmol types.
// These aliases cover only the common foundational types. They do not yet
// emulate Cocos ownership, autorelease pools, selectors, or legacy method APIs.

#include <axmol/base/Director.h>
#include <axmol/math/Rect.h>
#include <axmol/math/Vec2.h>
#include <axmol/scene/Node.h>
#include <axmol/scene/Scene.h>
#include <axmol/2d/Sprite.h>

namespace cocos2d {

// Geometry Dash 2.2081's common Cocos names mapped to Axmol equivalents.
using CCPoint = ax::Vec2;
using CCSize = ax::Size;
using CCRect = ax::Rect;
using CCNode = ax::Node;
using CCScene = ax::Scene;
using CCSprite = ax::Sprite;
using CCDirector = ax::Director;

} // namespace cocos2d
