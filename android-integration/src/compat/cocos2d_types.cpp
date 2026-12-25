#include "falkana/compat/cocos2d_types.hpp"

#include <type_traits>

static_assert(std::is_same_v<cocos2d::CCPoint, ax::Vec2>);
static_assert(std::is_same_v<cocos2d::CCSize, ax::Size>);
static_assert(std::is_same_v<cocos2d::CCRect, ax::Rect>);
static_assert(std::is_same_v<cocos2d::CCNode, ax::Node>);
static_assert(std::is_same_v<cocos2d::CCScene, ax::Scene>);
static_assert(std::is_same_v<cocos2d::CCSprite, ax::Sprite>);
static_assert(std::is_same_v<cocos2d::CCDirector, ax::Director>);
static_assert(std::is_base_of_v<ax::Node, ax::Scene>);
static_assert(std::is_base_of_v<ax::Node, ax::Sprite>);

// This translation unit is intentionally compile-only. It proves the facade
// resolves against the pinned Axmol headers without initializing the renderer.
namespace falkana::compat {
void cocos2dTypeFacadeCompileProbe() noexcept {}
}
