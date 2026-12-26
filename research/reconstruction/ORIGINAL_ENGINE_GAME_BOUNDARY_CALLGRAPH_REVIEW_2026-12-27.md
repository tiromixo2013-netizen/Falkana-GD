# Original GD 2.2081 Engine/Game Boundary — Call-Graph Evidence Review

Date: 2026-12-27
Branch: `toolchain/reverse-engineering-lab`
Input: `gd-engine-game-boundary.zip`, Ghidra source run associated with boundary workflow.
This report is a measured review of the exported function and call-edge inventories. It does not claim that the original Cocos2d-x runtime has already been removed.

## 1. Inventory totals

The export contains 26,587 function records and 199,594 call/reference edges.

| Existing conservative bucket | Functions |
|---|---:|
| `engine_candidate` | 3,912 |
| `game_candidate` | 10,718 |
| `unclassified` | 11,121 |
| `platform_api_candidate` | 283 |
| `engine_api_candidate` | 165 |
| `external_unclassified` | 256 |
| `third_party_candidate` | 132 |

These buckets are only the first-pass script output. In particular, the `game_candidate` bucket is not a pure Geometry Dash count: demangling reveals standard-library and XML-library symbols among it. The `unclassified` bucket must not be assigned to either side without further evidence.

## 2. Strong Cocos evidence

All 3,912 `engine_candidate` records in this export have mangled names beginning with the Cocos2d namespace prefix. Demangling samples confirms concrete engine services and classes, including:

- `cocos2d::CCDirector` (84 function records)
- `cocos2d::CCSprite` (184)
- `cocos2d::CCLayer` (120)
- `cocos2d::CCNode`-related classes and extension controls (275)
- `cocos2d::CCTexture`-related classes (159)

This is strong evidence that the binary contains a substantial Cocos runtime implementation. It is not proof that all Cocos code is isolated from gameplay.

## 3. Cross-boundary call evidence

Call/reference edges by source and destination bucket:

| Source → destination | Edges |
|---|---:|
| `game_candidate → engine_candidate` | 35,137 |
| `engine_candidate → game_candidate` | 1,384 |
| `game_candidate → unclassified` | 31,772 |
| `unclassified → game_candidate` | 6,838 |
| `unclassified → engine_candidate` | 1,904 |
| `engine_candidate → unclassified` | 2,615 |

The direction matters: the 35,137 outgoing references from candidate game functions to Cocos functions mean the game code is heavily coupled to engine APIs. We cannot simply delete the Cocos implementation and expect the original gameplay functions to run.

Most frequently referenced Cocos targets from candidate game functions include:

| Cocos API | References |
|---|---:|
| `CCArray::addObject` | 6,331 |
| `CCPoint::CCPoint(float,float)` | 5,588 |
| `CCDirector::sharedDirector` | 1,244 |
| `CCString::createWithFormat` | 1,220 |
| `CCSprite::createWithSpriteFrameName` | 1,173 |
| `CCArray::objectAtIndex` | 1,074 |
| `CCNode::convertToNodeSpace` | 761 |
| `CCObject::release` | 694 |
| `CCObject::retain` | 655 |
| `CCNode::runAction` | 516 |

These are priority adapter/reconstruction surfaces, not a complete list.

## 4. Geometry Dash class evidence

Demangling the candidate game symbols surfaces recognizable gameplay classes, including `GJBaseGameLayer`, `GameObject`, `PlayerObject`, `PlayLayer`, `LevelEditorLayer`, `GameManager`, and `GJEffectManager`. However, the same bucket also contains `std`, `pugi`, `tinyxml2`, and other library symbols. The next boundary pass must classify by demangled owner and corroborate ambiguous classes through call graph, RTTI/vtables, and data references.

## 5. Engineering conclusion

**The original Cocos engine is identified, but it is not yet separated from the original game binary.**

The Falkana runtime-side Cocos compatibility facade was removed earlier and its Axmol adapter is a separate, successful build. That does not sever the original `libcocos2dcpp.so` dependencies. The call graph demonstrates extensive game-to-engine coupling.

A real replacement requires:
1. Recovering the actual GD object/data model and separating it from Cocos node ownership.
2. Replacing Cocos collection/string/refcount semantics used by game code, starting with the high-frequency APIs above.
3. Replacing scene graph, sprite/texture, action/scheduler, coordinate conversion, and Director services with Axmol-backed adapters.
4. Keeping gameplay logic engine-neutral and routing only presentation through the Axmol adapter.
5. Proving no Cocos symbols or Cocos ABI are required by the final Falkana runtime, then testing the reconstructed game on Android.

Do not label this complete until the original game logic links and runs without the Cocos runtime.

## 6. Immediate next extraction

The focused PlayLayer object-creation export is running in GitHub Actions. It searches for `prepareCreateObjectsFromSetup` and `processCreateObjectsFromSetup`, exports direct `PlayLayer::init` callees, and records C/assembly/xrefs. Those routines are the next bridge from level payload to concrete game-object state.
