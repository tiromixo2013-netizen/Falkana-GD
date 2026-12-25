#include "falkana/compat/cocos2d_math.hpp"

#include <type_traits>

static_assert(std::is_same_v<cocos2d::CCPoint, ax::Vec2>);
static_assert(std::is_same_v<cocos2d::CCSize, ax::Size>);
static_assert(std::is_same_v<cocos2d::CCRect, ax::Rect>);
static_assert(std::is_same_v<cocos2d::CCObject, ax::Object>);
static_assert(std::is_same_v<cocos2d::CCNode, ax::Node>);
static_assert(std::is_same_v<cocos2d::CCLayer, ax::Layer>);
static_assert(std::is_same_v<cocos2d::CCMenuItem, ax::MenuItem>);
static_assert(std::is_same_v<cocos2d::CCAction, ax::Action>);
static_assert(std::is_same_v<cocos2d::CCActionInterval, ax::ActionInterval>);
static_assert(std::is_same_v<cocos2d::CCAnimation, ax::Animation>);
static_assert(std::is_same_v<cocos2d::CCLabel, ax::Label>);
static_assert(std::is_same_v<cocos2d::CCProgressTimer, ax::ProgressTimer>);
static_assert(std::is_same_v<cocos2d::CCDrawNode, ax::DrawNode>);
static_assert(std::is_same_v<cocos2d::CCScene, ax::Scene>);
static_assert(std::is_same_v<cocos2d::CCSprite, ax::Sprite>);
static_assert(std::is_same_v<cocos2d::CCDirector, ax::Director>);
static_assert(std::is_base_of_v<ax::Object, ax::Node>);
static_assert(std::is_base_of_v<ax::Node, ax::Layer>);
static_assert(std::is_base_of_v<ax::Node, ax::Scene>);
static_assert(std::is_base_of_v<ax::Node, ax::Sprite>);

namespace falkana::compat {
void cocos2dTypeFacadeCompileProbe() noexcept {
    const auto a = cocos2d::ccp(2.0f, 3.0f);
    const auto b = cocos2d::ccp(4.0f, 5.0f);
    const auto c = cocos2d::ccpLerp(a, b, 0.5f);
    const auto d = cocos2d::ccpCompMult(c, b);
    (void)cocos2d::ccpDistance(a, b);
    (void)cocos2d::ccpLength(d);
    (void)cocos2d::ccpNormalize(d);
    (void)cocos2d::ccpForAngle(0.5f);
    (void)cocos2d::ccpToAngle(c);
    (void)cocos2d::ccpRotateByAngle(c, a, 0.25f);
    (void)cocos2d::ccpClamp(c, a, b);
    (void)cocos2d::ccpFuzzyEqual(a, b, 0.1f);
    (void)cocos2d::ccpAngle(a, b);
    (void)cocos2d::ccpAngleSigned(a, b);
    (void)cocos2d::CCSizeMake(10.0f, 20.0f);
    (void)cocos2d::CCRectMake(0.0f, 0.0f, 10.0f, 20.0f);
    (void)cocos2d::CCPointFromString("{1.0, 2.0}");
}
}
