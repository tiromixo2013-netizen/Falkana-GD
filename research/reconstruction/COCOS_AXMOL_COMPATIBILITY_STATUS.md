# Cocos2d-x 2.0.8 / Geometry Dash 2.2081 → Axmol compatibility status

Pinned Axmol revision: `41d1979b406518176f86ac459470850dbef92e77`  
Pinned Geode bindings: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`  
Target ABI: Android `arm64-v8a`

## Compile facade

`include/falkana/compat/cocos2d_types.hpp` provides name-level aliases for common legacy types:

| Legacy name | Axmol type |
|---|---|
| `CCObject` | `ax::Object` |
| `CCNode` | `ax::Node` |
| `CCLayer` | `ax::Layer` |
| `CCScene` | `ax::Scene` |
| `CCSprite` | `ax::Sprite` |
| `CCMenuItem` | `ax::MenuItem` |
| `CCAction` | `ax::Action` |
| `CCActionInterval` | `ax::ActionInterval` |
| `CCAnimation` | `ax::Animation` |
| `CCLabel` | `ax::Label` |
| `CCProgressTimer` | `ax::ProgressTimer` |
| `CCDrawNode` | `ax::DrawNode` |
| `CCDirector` | `ax::Director` |
| `CCPoint / CCSize / CCRect` | `ax::Vec2 / ax::Size / ax::Rect` |

`cocos2d_math.hpp` supplies a focused set of vector helpers. The Android shared-library workflow compiles a probe against the exact pinned Axmol headers. The latest successful artifact predates the node-adapter additions; the current node compile probe is pending CI verification.

## CCNode source adapters added

`include/falkana/compat/cocos2d_node_compat.hpp` adds explicit free-function adapters for:

- Cocos `setZOrder/getZOrder` → Axmol `setLocalZOrder/getLocalZOrder`.
- Cocos-style child lookup by tag, implemented by scanning Axmol's child vector.
- Child enumeration as an owning `std::vector<CCNode*>` snapshot, not a fake `CCArray*`.
- Child removal, remove-by-tag, remove-all-with-cleanup, and remove-from-parent cleanup calls.

The Android compile probe now calls these adapters and uses Axmol's `CCNode::create()` factory. Additional transform/property adapters cover position, uniform/nonuniform scale, rotation, anchor point, content size, visibility, opacity, and cascade-opacity state. A scan of the recovered gameplay decompilation also found concrete `CCNode` call sites for `convertToWorldSpace`, `convertToNodeSpace`, `runAction`, `getActionByTag`, `stopActionByTag`, `stopAllActions`, and `scheduleUpdate`; thin Axmol-backed adapters and compile-probe calls now cover those APIs as well. `sortAllChildren` is exposed as a source helper, but the separate GD `qsortAllChildrenWithIndex` implementation is not assumed equivalent. These are thin source-level calls to Axmol methods; they do not claim pixel-identical transform or lifecycle behavior. This is a compile/API probe, not a runtime scene-graph behavior test. No existing Geometry Dash call sites have yet been globally rewritten to use these adapters.

## Semantic gaps — intentionally not hidden

A C++ type alias does not make two engine APIs behaviorally or ABI compatible:

- Cocos `CCObject` retain/release/autorelease behavior is not reproduced by the Axmol alias.
- Cocos `CCNode::getChildren()` returns `CCArray*`; Axmol returns `ax::Vector<ax::Node*>&`. The snapshot helper is not a drop-in `CCArray` replacement.
- Cocos vertex-Z is not blindly mapped to Axmol position-Z/global-Z; rendering/depth semantics need separate verification.
- Cocos `CCDirector` scene stack, timing, GL view, and projection APIs differ from Axmol's lifecycle/renderer interface.
- Cocos `CCLayer` touch/keyboard/accelerometer delegates differ from Axmol event listeners.
- Sprite texture-atlas, display-frame, blend, and legacy GL state APIs need explicit adapters.
- Selector scheduling, action factories, autorelease pools, affine transforms, color/blend, texture formats, and GL readback remain incomplete.

## Next implementation order

1. Inventory actual recovered Geometry Dash call sites against the 2.2081 Broma declarations and Android Ghidra references.
2. Verify the expanded CCNode transform/property adapters against pinned Axmol headers in Android CI, then add runtime tests for child order, transforms, and cleanup. Extend further only where recovered call-site evidence requires it.
3. Implement Sprite/frame/texture and Label/animation adapters.
4. Implement Android input/event routing, scheduler, and resource lifetime.
5. Connect recovered Geometry Dash scene/layer entry points and package the Android APK.

No Cocos binary ABI compatibility or complete Geometry Dash port is claimed. This is a source-porting layer compiled into the Axmol-based library.

## Recovered gameplay call-site sample

The checked-in `research/reconstruction/original-gameplay-core.decompiled.c` is a selected decompilation sample, not the complete game library. Counting qualified engine calls in that file yields:

| API | Calls in this sample |
|---|---:|
| `CCNode::runAction` | 10 |
| `CCNode::stopActionByTag` | 6 |
| `CCNode::stopAllActions` | 3 |
| `CCNode::getActionByTag` | 2 |
| `CCNode::convertToWorldSpace` | 1 |
| `CCNode::convertToNodeSpace` | 1 |
| `CCNode::scheduleUpdate` | 1 |
| `CCNode::qsortAllChildrenWithIndex` | 1 |

The first seven have corresponding thin Axmol-backed source helpers/probe coverage, except that this list does not imply the decompiled functions have been globally rewritten or linked into the gameplay target. `qsortAllChildrenWithIndex` remains unresolved; it is not silently replaced with `sortAllChildren`. The same sample includes `CCDirector::sharedDirector/getWinSize/getScreenRight`, `CCSequence::create`, and texture-cache/texture-parameter calls. A separate `cocos2d_director_compat.hpp` now supplies `sharedDirector`, `getWinSize`, `getWinSizeInPixels`, `getVisibleSize`, and `getVisibleOrigin` adapters using Axmol's `Director::getInstance` and render-view metrics; `getScreenRight` remains unresolved pending exact behavior evidence. `CCSequence::create` and texture-cache/texture-parameter calls remain separate compatibility work items.

## Sprite and texture-cache adapter pass (compile verification pending)

The selected gameplay decompilation contains concrete calls to `CCSprite::create(filename)`, `CCTextureCache::sharedTextureCache()`, `CCTextureCache::addImage(path, false)`, and `CCTexture2D::setTexParameters`. The new `cocos2d_texture_compat.hpp` provides Axmol-backed source helpers for those paths:

- sprite creation from a filename or an existing Axmol texture;
- texture-cache access through `Director::getInstance()->getTextureCache()`;
- image lookup/loading by key/path;
- translation of legacy GL min/mag filters and S/T wrap values into Axmol `rhi::SamplerDesc`.

The compile probe uses the observed `slidergroove2.png` texture call and the decompiled sampler values (linear min/mag, repeat S/T). This is API/compile coverage only. It does not prove resource search-path parity, Cocos texture-cache key semantics, GL upload/readback behavior, mipmap equivalence, texture lifetime, or that recovered game functions are now linked to these helpers. Android CI must pass before these adapters are counted as build-verified.

## Action-sequence adapter pass (compile verification pending)

The selected decompilation uses `CCDelayTime::create`, `CCSequence::create`, `CCScaleTo::create`, and `CCHide::create` alongside selector-based `CCCallFunc::create(target, selector, data)`. The facade now exposes Axmol type aliases for `Sequence`, `DelayTime`, `ScaleTo`, `Hide`, `CallFunc`, and `FiniteTimeAction`, plus explicit helpers to create a callback action from `std::function<void()>` and a two-action sequence.

Important boundary: Axmol's `CallFunc` accepts a C++ callable; the original Cocos selector/member-function representation is not binary-compatible and has not been mapped automatically. Each recovered selector must be resolved to its actual method and converted to a safe lambda/callable with correct target lifetime. The Android compile probe exercises the supported type/API shapes only. It does not yet recreate the original selector dispatch or action scheduling timing.
