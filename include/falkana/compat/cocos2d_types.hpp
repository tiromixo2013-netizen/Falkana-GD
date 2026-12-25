#pragma once

// Phase-1 Cocos2d-x source compatibility names backed by real Axmol types.
// These aliases cover only the common foundational types. They do not yet
// emulate Cocos ownership, autorelease pools, selectors, or legacy method APIs.

#include <axmol/base/Director.h>
#include <axmol/base/Object.h>
#include <axmol/math/Rect.h>
#include <axmol/math/Vec2.h>
#include <axmol/scene/Node.h>
#include <axmol/scene/Scene.h>
#include <axmol/2d/Sprite.h>
#include <axmol/renderer/Texture2D.h>
#include <axmol/renderer/TextureCache.h>
#include <axmol/2d/Layer.h>
#include <axmol/2d/MenuItem.h>
#include <axmol/2d/Action.h>
#include <axmol/2d/ActionInterval.h>
#include <axmol/2d/ActionInstant.h>
#include <axmol/2d/Animation.h>
#include <axmol/2d/Label.h>
#include <axmol/2d/ProgressTimer.h>
#include <axmol/2d/DrawNode.h>

namespace cocos2d {

// Geometry Dash 2.2081's common Cocos names mapped to Axmol equivalents.
using CCPoint = ax::Vec2;
using CCSize = ax::Size;
using CCRect = ax::Rect;
using CCObject = ax::Object;
using CCNode = ax::Node;
using CCLayer = ax::Layer;
using CCMenuItem = ax::MenuItem;
using CCAction = ax::Action;
using CCFiniteTimeAction = ax::FiniteTimeAction;
using CCActionInterval = ax::ActionInterval;
using CCSequence = ax::Sequence;
using CCDelayTime = ax::DelayTime;
using CCScaleTo = ax::ScaleTo;
using CCCallFunc = ax::CallFunc;
using CCHide = ax::Hide;
using CCAnimation = ax::Animation;
using CCLabel = ax::Label;
using CCProgressTimer = ax::ProgressTimer;
using CCDrawNode = ax::DrawNode;
using CCScene = ax::Scene;
using CCSprite = ax::Sprite;
using CCTexture2D = ax::Texture2D;
using CCTextureCache = ax::TextureCache;
using CCDirector = ax::Director;

} // namespace cocos2d
