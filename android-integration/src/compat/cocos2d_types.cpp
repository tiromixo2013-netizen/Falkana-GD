#include "falkana/compat/cocos2d_action_compat.hpp"
#include "falkana/compat/cocos2d_director_compat.hpp"
#include "falkana/compat/cocos2d_math.hpp"
#include "falkana/compat/cocos2d_node_compat.hpp"
#include "falkana/compat/cocos2d_texture_compat.hpp"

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
    auto* delayAction = cocos2d::CCDelayTime::create(0.25f);
    auto* callbackAction = cocos2d::compat::createCallFunc([] {});
    auto* sequenceAction = cocos2d::CCSequence::create(delayAction, nullptr);
    auto* twoStepSequence = cocos2d::compat::createSequence(delayAction, callbackAction);
    auto* scaleAction = cocos2d::CCScaleTo::create(0.25f, 1.0f, 1.0f);
    auto* hideAction = cocos2d::CCHide::create();
    (void)sequenceAction;
    (void)twoStepSequence;
    (void)scaleAction;
    (void)hideAction;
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

    auto* textureCache = cocos2d::compat::sharedTextureCache();
    if (textureCache) {
        auto* texture = cocos2d::compat::addImage(*textureCache, "slidergroove2.png", false);
        (void)cocos2d::compat::getTextureForKey(*textureCache, "slidergroove2.png");
        if (texture) {
            const cocos2d::compat::CCTexParams params{
                cocos2d::compat::kGLLinear,
                cocos2d::compat::kGLLinear,
                cocos2d::compat::kGLRepeat,
                cocos2d::compat::kGLRepeat};
            cocos2d::compat::setTexParameters(*texture, params);
            (void)cocos2d::compat::createSprite(texture);
        }
    }
    (void)cocos2d::compat::createSprite("slidergroove2.png");

    auto* director = cocos2d::compat::sharedDirector();
    if (director) {
        (void)cocos2d::compat::getWinSize(*director);
        (void)cocos2d::compat::getWinSizeInPixels(*director);
        (void)cocos2d::compat::getVisibleSize(*director);
        (void)cocos2d::compat::getVisibleOrigin(*director);
    }

    auto* parent = cocos2d::CCNode::create();
    auto* child = cocos2d::CCNode::create();
    if (parent && child) {
        parent->addChild(child, 3, 77);
        cocos2d::compat::setPosition(*child, cocos2d::ccp(12.0f, 18.0f));
        (void)cocos2d::compat::getPosition(*child);
        cocos2d::compat::setScale(*child, 1.25f);
        cocos2d::compat::setScale(*child, 1.0f, 1.5f);
        (void)cocos2d::compat::getScale(*child);
        (void)cocos2d::compat::getScaleX(*child);
        (void)cocos2d::compat::getScaleY(*child);
        cocos2d::compat::setRotation(*child, 45.0f);
        (void)cocos2d::compat::getRotation(*child);
        cocos2d::compat::setAnchorPoint(*child, cocos2d::ccp(0.5f, 0.5f));
        (void)cocos2d::compat::getAnchorPoint(*child);
        cocos2d::compat::setContentSize(*child, cocos2d::CCSizeMake(64.0f, 64.0f));
        (void)cocos2d::compat::getContentSize(*child);
        cocos2d::compat::setVisible(*child, true);
        (void)cocos2d::compat::isVisible(*child);
        cocos2d::compat::setOpacity(*child, 192);
        (void)cocos2d::compat::getOpacity(*child);
        cocos2d::compat::setCascadeOpacityEnabled(*child, true);
        (void)cocos2d::compat::isCascadeOpacityEnabled(*child);
        (void)cocos2d::compat::convertToWorldSpace(*child, cocos2d::ccp(1.0f, 2.0f));
        (void)cocos2d::compat::convertToNodeSpace(*child, cocos2d::ccp(1.0f, 2.0f));
        (void)cocos2d::compat::getActionByTag(*child, 3);
        cocos2d::compat::stopActionByTag(*child, 3);
        cocos2d::compat::stopAllActions(*child);
        cocos2d::compat::scheduleUpdate(*child);
        cocos2d::compat::sortAllChildren(*parent);
        cocos2d::compat::setZOrder(*child, 4);
        (void)cocos2d::compat::getZOrder(*child);
        (void)cocos2d::compat::getChildrenSnapshot(*parent);
        (void)cocos2d::compat::getChildrenCount(*parent);
        (void)cocos2d::compat::getChildByTag(*parent, 77);
        cocos2d::compat::removeChild(*parent, child, false);
        cocos2d::compat::removeChildByTag(*parent, 77, true);
        cocos2d::compat::removeAllChildrenWithCleanup(*parent, true);
        cocos2d::compat::removeFromParentAndCleanup(*child, false);
    }
}
}
