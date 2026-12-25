# Cocos2d-x 2.0.8 / Geometry Dash 2.2081 → Axmol compatibility status

Pinned Axmol revision: `41d1979b406518176f86ac459470850dbef92e77`
Pinned Geode bindings: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`
Target ABI: Android `arm64-v8a`

## What is compile-verified

The phase-one facade in `include/falkana/compat/cocos2d_types.hpp` maps common names to real Axmol classes:

| Legacy name | Axmol type |
|---|---|
| `CCObject` | `ax::Object` |
| `CCNode` | `ax::Node` |
| `CCLayer` | `ax::Layer` |
| `CCLayer` | `ax::Layer` |
| `CCScene` | `ax::Scene` |
| `CCSprite` | `ax::Sprite` |
| `CCMenuItem` | `ax::MenuItem` |
| `CCMenuItem` | `ax::MenuItem` |
| `CCAction` | `ax::Action` |
| `CCActionInterval` | `ax::ActionInterval` |
| `CCActionInterval` | `ax::ActionInterval` |
| `CCAnimation` | `ax::Animation` |
| `CCLabel` | `ax::Label` |
| `CCProgressTimer` | `ax::ProgressTimer` |
| `CCDrawNode` | `ax::DrawNode` |
| `CCLabel` | `ax::Label` |
| `CCProgressTimer` | `ax::ProgressTimer` |
| `CCDrawNode` | `ax::DrawNode` |
| `CCDirector` | `ax::Director` |
| `CCPoint / CCSize / CCRect` | `ax::Vec2 / ax::Size / ax::Rect` |

The math facade in `cocos2d_math.hpp` supplies a focused set of common Cocos vector helpers using Axmol `Vec2`: point/size/rect constructors, length/distance/normalize/lerp, component multiply, angle conversion, rotation, clamp, and fuzzy comparison. The Android shared-library workflow compiles a probe that includes these headers and instantiates the helper calls. This is a type/API smoke test only, not proof that all Geometry Dash call sites compile.

## Important semantic gaps — do not paper over these

A C++ type alias does not make two engine APIs behaviorally or ABI compatible. In particular:

- Cocos `CCObject` has retain/release/autorelease and legacy tag/visitor behavior. Axmol `Object` has its own lifetime contract. The alias is only a name-level compile bridge; object ownership and autorelease pool parity are not established.
- Cocos `CCNode::getChildren()` returns a `CCArray*`; Axmol returns `ax::Vector<ax::Node*>&`. This is a real container/API mismatch and needs a deliberate adapter, not a cast.
- Cocos `CCNode::setZOrder/getZOrder` correspond most closely to Axmol `setLocalZOrder/getLocalZOrder`; Cocos vertex-Z and Axmol global-Z are not assumed equivalent.
- Cocos `CCDirector` exposes legacy scene stack, timing, GL view, and projection APIs. Axmol `Director` has a different lifecycle and renderer interface. The alias does not implement those missing calls.
- Cocos `CCLayer` touch/keyboard/accelerometer delegate APIs differ from Axmol's event listener system. No input behavior is claimed as ported.
- Cocos sprite texture-atlas, display-frame, blend, and legacy GL state APIs require explicit mapping to Axmol Sprite/RHI; aliasing `CCSprite` is not sufficient.
- Cocos selector-based scheduling/actions and autorelease factories need explicit lifetime/callback adapters.
- Cocos affine transform, color/blend, texture pixel formats, and GL readback paths need dedicated compatibility work.

## Next implementation order

1. Use the 2.2081 Broma declarations plus Android Ghidra references to inventory actual call sites in the recovered game code.
2. Implement the high-frequency `CCNode` transform/child/action surface first, with ownership and child-container semantics explicit.
3. Implement Sprite/frame/texture and Label/animation adapters.
4. Implement Android input/event routing and scheduler compatibility.
5. Add behavior tests for transform hierarchy, child insertion/removal order, actions, touch coordinates, and resource lifetime.
6. Only then connect recovered Geometry Dash scene/layer entry points and package the Android APK.

No Cocos binary ABI compatibility is claimed. This facade is a source-porting layer compiled into the new Axmol-based library.
