# Geometry Dash 2.2081 Cocos -> Axmol compatibility inventory

Snapshot: 2026-12-22
Target: Android ARM64 Geometry Dash 2.2081 original native library.
Evidence: `gd2081-physics-extraction` artifact, `elf-symbols.txt`, generated from the inspected original ELF dynamic symbol table. C++ names were demangled with `c++filt`.

## 1. Verified symbol inventory

| Item | Count | Interpretation |
|---|---:|---|
| Symbol rows whose mangled name contains `cocos2d` | 8,212 | Exported/dynamic symbol inventory, not a count of call sites |
| Function symbols | 7,227 | Cocos methods/functions and thunks |
| Object symbols | 985 | Includes vtables, RTTI-related objects, globals and data |
| Vtable symbols (`_ZTV`) | 312 | Concrete ABI evidence; not all are necessarily instantiated during gameplay |
| Demangled Cocos type/namespace tokens | 529 | Includes the `extension` namespace token; not a count of runtime classes |
| Undefined Cocos symbols in this inspected dynsym | 0 | No external Cocos imports visible in this table |

The original ELF dynamic metadata identifies the library SONAME as `libcocos2dcpp.so` and lists GLES as a needed dependency. The absence of undefined Cocos symbols in this dynsym is consistent with Cocos implementation being bundled in the original library. It does **not** prove that every internal call site or dependency has been mapped.

## 2. Highest-priority runtime families

The counts below are symbol-name matches after demangling. They rank investigation effort; they do not measure runtime frequency.

| Family / type | Symbol matches | Axmol target | Required bridge |
|---|---:|---|---|
| CCObject | 1,303 | ax::Object | **ABI mirror + lifetime bridge**; never cast |
| CCArray | 426 | ax containers / adapter-owned storage | **Layout + ownership adapter** |
| CCTouch | 245 | ax::EventTouch / touch data | **Input event translation** |
| CCNode | 209 | ax::Node | **Original-pointer identity + shadow-node bridge** |
| CCPoint | 198 | ax::Vec2 | Value conversion; verify ABI at call boundaries |
| CCParticleSystem | 131 | ax particle system | State/configuration adapter |
| CCSprite | 105 | ax::Sprite | Sprite/frame/texture adapter |
| CCDirector | 94 | ax Director / application lifecycle | Singleton and lifecycle facade |
| CCLayer | 74 | ax::Layer | Scene/input lifecycle adapter |
| CCLabelBMFont | 71 | Axmol BMFont label API | Font/layout adapter |
| CCTexture2D | 63 | ax::Texture2D | Texture ownership/format adapter |
| CCDictionary | 58 | adapter-owned map | Container/key/value conversion |
| CCSpriteBatchNode | 50 | Axmol batching/render path | Batch semantics adapter |
| CCMenu | 49 | ax menu/node composition | Menu/input behavior adapter |
| CCTextFieldTTF | 47 | Axmol text field facilities | IME/focus/input adapter |
| CCRenderTexture | 44 | ax::RenderTexture | Render-target lifecycle adapter |
| CCFileUtils | 43 | Axmol FileUtils / asset resolver | Search-path and asset-key adapter |
| CCLabelTTF | 43 | Axmol label API | Font/text measurement adapter |
| CCGLProgram | 40 | Axmol Program/ProgramState + Vulkan shader path | Shader/resource translation; no GLES runtime |
| CCMotionStreak | 39 | Axmol MotionStreak | Existing narrow adapter needs call-site wiring |
| CCParticleSystemQuad | 39 | Axmol particle renderer | Particle/render adapter |
| CCTouchDispatcher | 37 | Axmol event dispatcher | Registration, priority and swallow semantics |
| CCParticleBatchNode | 37 | Axmol particle batching | Batch ownership/render adapter |
| CCSpriteFrame | 31 | ax::SpriteFrame | Frame cache/texture ownership adapter |
| CCScheduler | 29 | Axmol Scheduler | Callback identity, interval and pause semantics |
| CCTextureCache | 27 | Axmol texture cache | Cache key and lifetime adapter |
| CCActionManager | 23 | Axmol ActionManager | Target identity and action lifecycle |
| CCAnimation / CCAnimationCache | 19 each | Axmol animation facilities | Frame timing/cache adapter |

Other substantial families include CCLayerRGBA, CCNodeRGBA, CCTextureAtlas, CCDrawNode, CCString, CCProgressTimer, CCClippingNode, CCMenuItem variants, CCComponent, CCIMEDispatcher, CCKeyboardDispatcher, CCScrollLayer and cocos2d::extension UI/network classes.

## 3. ABI policy

1. Original Geometry Dash objects remain original objects. Their addresses, vtables, field offsets, refcounts and destructor paths are not Axmol objects.
2. Axmol owns separate presentation-side objects. The bridge maps original object identity to an Axmol shadow object using the existing generation-safe binding registry.
3. Cocos value types (points, sizes, rectangles, colors) are converted by explicit value adapters after size/alignment/precision checks.
4. Collections are copied or viewed through verified layout adapters; an original CCArray is never reinterpreted as an Axmol container.
5. Virtual dispatch must be mapped per concrete receiver and slot. Do not globally replace vtables or assume equal slot layouts.
6. Internal original call sites must be redirected through verified thunks or supported by a compatible original-object facade. A PLT-only hook is insufficient because this inspected symbol table contains no undefined Cocos symbols.
7. Rendering, textures, shaders and platform presentation terminate in Axmol's Vulkan 1.1 backend. No Cocos engine runtime or GLES fallback is permitted in the final app.

## 4. Existing Falkana implementation to reuse

- `Gd22081CocosObjectAbi.h`: original CCObject prefix and refcount/destructor contract.
- `Gd22081CCNodeAbi.h`: original CCNode size and known field offsets.
- `Gd22081CCArrayAbi.h` and `Gd22081CCArrayStorageOps.*`: original array layout and storage operations.
- `CocosNodeBindingRegistry.h`, `CocosNodeTreeCompat.h`, `CocosNodeArrayCompat.h`: identity, scene-tree and child-order bridge. `CocosNodeTreeCompat` now exposes subtree invalidation for runtime-owned roots.
- `CocosNodeReverseCompat.h`: reverse Axmol -> original identity, parent, child-by-tag/name/index and complete child-list snapshots. It validates all child bindings before publishing a result; mapped child counts exclude unbound Axmol-only children.
- `CocosNodeCompat.h`: narrow mapped-node accessors.
- `Gd22AxmolRuntime.*`: mapped action, sprite, transform, scheduler and lifecycle operations; includes a factory-based shadow-node creation/attachment path, safe mapped-node removal, and `synchronizeOriginalNodeState` for applying a decoded presentation snapshot.
- `CocosNodeStateCompat.h`: decoded CCNode presentation snapshot (position, anchor, size, rotation, scale, skew, z-order, tag, color, opacity, visibility and cascade flags). It intentionally contains values supplied by verified source accessors; it does not guess original object offsets.
- `Gd22PointerCompat.*`: Axmol pointer listener adapter.
- `Gd22AudioCompat.*`: audio facade.
- Runtime Sprite operations now include texture/frame changes, texture rectangles (rotated/untrimmed overload), and both flip axes with readback.

These are adapter building blocks, not evidence that original Cocos call sites have already been redirected. The current runtime requires explicit registrations/callbacks; it does not automatically intercept all original Cocos calls.

## 5. Implementation order

### Pass A — object and container foundation
- Lock down CCObject retain/release/autorelease behavior and destructor slot handling with tests.
- Complete CCArray, CCDictionary and CCSet element ownership, mutation and iteration contracts.
- Validate CCNode field offsets and child-array ownership against multiple concrete original receivers.

### Pass B — scene and rendering objects
- Map CCSprite, CCSpriteFrame, CCTexture2D, CCTextureCache and CCTextureAtlas.
- Translate transforms, visibility, opacity, color, z-order, anchor and content-size semantics.
- Add explicit adapters for batch nodes, clipping, progress, draw nodes and motion streaks.
- Translate shader/material behavior to Axmol's Vulkan shader pipeline; do not forward GLES calls.

### Pass C — actions, scheduler and gameplay-facing callbacks
- Map CCAction/CCActionManager/CCAnimation timing and target semantics.
- Map CCScheduler callback identity, interval, repeat, delay, pause and unschedule behavior.
- Bind original game update callbacks only after their receiver/argument ABI is verified.

### Pass D — touch, text and menus
- Map touch phases, IDs, coordinates, priority, swallow and cancellation.
- Map menu activation and item callback order.
- Map text input, keyboard and IME focus/lifecycle.

### Pass E — less-used engine families
- Particles, MotionStreak, TMX, transitions, grids, render textures and cocos2d::extension controls.
- Classify each as used by Geometry Dash gameplay, used only in menus/tools, or unused after call-site/reference analysis.

## 6. Current blockers and acceptance criteria

The symbol inventory is a type/method census, not a complete call graph. Before implementing a family, extract its exact original methods, vtable address point, slot targets, field accesses and concrete receiver types from the ELF. For each bridge, add tests for ownership, lifetime, ordering, timing and callback parity.

Do not claim full Cocos compatibility until:
- all gameplay-reachable original Cocos call paths are classified;
- each reachable path is routed to a verified Axmol adapter or a deliberately preserved non-rendering original-object operation;
- original gameplay logic continues to execute, rather than being replaced by a simulation scaffold;
- the final ARM64 ELF contains no GLES/EGL dependency or import;
- a real device run demonstrates playable original levels, touch, audio, camera zoom and exit behavior.


## 7. Exact ARM64 method anchors recovered from the original 2.2081 ELF

The following are original ELF virtual addresses and symbol sizes from `elf-symbols.txt`. They are **method entry points**, not call-site addresses and not permission to patch the code blindly.

### CCNode core methods

| Original method | ELF VA | Size | Adapter target |
|---|---:|---:|---|
| `CCNode::getPosition()` | `0x00aca8c0` | 8 | mapped Axmol node position, value copy |
| `CCNode::setPosition(CCPoint const&)` | `0x00aca8c8` | 32 | explicit CCPoint -> ax::Vec2 conversion |
| `CCNode::getRotation()` | `0x00aca7e0` | 8 | mapped Axmol node rotation |
| `CCNode::setVisible(bool)` | `0x00aca91c` | 8 | mapped Axmol visibility |
| `CCNode::addChild(CCNode*)` | `0x00aca9e0` | 36 | identity-checked tree attach; original child pointer never passed to Axmol |
| `CCNode::addChild(CCNode*, int)` | `0x00aca9c0` | 32 | same, preserving local Z |
| `CCNode::addChild(CCNode*, int, int)` | `0x00acca7c` | 208 | same, preserving local Z and tag |
| `CCNode::reorderChild(CCNode*, int)` | `0x00acab1c` | 96 | identity-checked Axmol reorder |
| `CCNode::removeChild(CCNode*)` | `0x00acaa74` | 32 | detach with verified cleanup policy |
| `CCNode::removeChild(CCNode*, bool)` | `0x00acc9ec` | 20 | detach + subtree invalidation before cleanup |
| `CCNode::removeChildByTag(int, bool)` | `0x00acaab4` | 72 | resolve original child by tag, then mapped detach |
| `CCNode::getPosition(float*, float*)` | `0x00aca8e8` | 20 | copy mapped x/y to validated output pointers |

### CCSprite core methods

| Original method | ELF VA | Size | Adapter target |
|---|---:|---:|---|
| `CCSprite::setTextureRect(CCRect const&, bool, CCSize const&)` | `0x00b14db4` | 708 | Axmol Sprite texture-rect adapter; preserve rotated/trimmed frame semantics |
| `CCSprite::setTextureRect(CCRect const&)` | `0x00b148a0` | 36 | same, default flags only after behavior parity confirmed |
| `CCSprite::setTextureCoords(CCRect const&)` | `0x00b15080` | 516 | do not map directly until UV orientation/atlas behavior is verified |
| `CCSprite::setDisplayFrame(CCSpriteFrame*)` | `0x00b15284` | 128 | mapped SpriteFrame lookup; no original frame pointer passed to Axmol |
| `CCSprite::setDisplayFrameWithAnimationName(char const*, int)` | `0x00b15304` | 84 | Axmol animation/frame cache adapter |
| `CCSprite::setTexture(CCTexture2D*)` | `0x00b154a4` | 336 | mapped texture resource lookup; original texture pointer remains identity-only |

### Verified vtable anchors

- Original `cocos2d::CCNode` vtable symbol: `0x01200120`, size 896 bytes; address point `0x01200130`; 110 function slots after the two-word Itanium ABI header.
- Original `cocos2d::CCSprite` vtable symbol: `0x01218510`, size 1416 bytes.
- Original `cocos2d::CCNodeRGBA` vtable symbol: `0x012004a0`, size 1136 bytes.
- Original `cocos2d::CCSpriteBatchNode` vtable symbol: `0x01218ae0`, size 976 bytes.

These vtable sizes differ materially from Axmol classes. The original vtable must not be replaced with an Axmol vtable. A slot bridge requires decoding each slot's original target and receiver ABI, then routing only verified slots.

## 8. What can be connected now vs. what still needs binary call-site evidence

**Already implemented as callable adapter operations:** factory-based shadow-node creation and root/child attachment; mapped subtree removal with pointer-listener cleanup and generation-safe binding invalidation; decoded node-state synchronization; mapped node transforms/visibility and full shadow-state readback; forward/reverse tree identity queries, attach/reorder/detach; original CCArray child-order synchronization; sprite-frame and texture updates; action start/stop; scheduler callback registration; pointer-listener registration; audio facade.

**Not yet connected to the original game's internal call paths:** the above adapters are invoked through Falkana's explicit runtime API. The original Cocos method bodies and game call sites have not been globally redirected. Their presence in the ELF symbol table does not make them route automatically into Axmol.

The next safe redirection unit is a small, verified call-site set for one gameplay-reachable operation (for example a known PlayerObject transform read), with:
1. exact caller instruction VA and instruction bytes from the original ELF;
2. proof of the receiver's concrete original type and lifetime at that point;
3. exact argument/return ABI and any output-pointer behavior;
4. a dedicated thunk that resolves the original identity to its Axmol shadow object;
5. an original-behavior fallback for unmapped objects;
6. a binary-level test that confirms only the intended branch/call is redirected.

Do not patch the Cocos method entry point globally: the same method can be called by menus, editor objects, gameplay objects and engine internals with different lifecycle expectations. Do not patch a virtual slot until its full slot target and all concrete overrides are decoded.



### Reverse hierarchy and state readback

The reverse bridge now exposes original identities for mapped Axmol nodes,
their mapped parents, children by tag/name/index, mapped child counts, and a complete ordered child-identity
snapshot. A partially mapped child list fails atomically; it never returns a
partial array that could be mistaken for the original Cocos child list.
`snapshotShadowNodeStateForOriginal` similarly reads a complete validated
Axmol state snapshot for Cocos-facing getter thunks. These are callable bridge
operations; original Cocos getters are still not automatically redirected.

## 9. Runtime integration boundary — important

The current Android workflow downloads the verified Geometry Dash 2.2081 APK, but
`tools/prepare_original_gd_assets.py` intentionally extracts only members under
`assets/`. It does **not** extract, load, link, or package
`lib/arm64-v8a/libcocos2dcpp.so`. The resulting Falkana APK is therefore an
Axmol application with original level/atlas assets, not yet a host for the
original native gameplay library.

Consequences:

- The current `Gd22AxmolRuntime` adapter APIs are callable integration points;
  no original RobTop/Cocos method calls are automatically redirected to them.
- `Gd22081CallsiteManifest.h` records verified instruction fingerprints and
  receiver evidence only. It is not an installed hook or patcher.
- The `getPosition` bridge is an ABI-compatible dispatch helper, but there is
  no live original-ELF trampoline or call-site patch installed in the app.
- The original PlayerObject/GameObject/BaseGameLayer logic is not compiled into
  `libFalkana.so`; gameplay callback slots remain intentionally unbound.
- Shipping the original `libcocos2dcpp.so` as-is is not an acceptable shortcut:
  its inspected ELF has GLES dependencies, while Falkana's final Android target
  is required to remain Vulkan-only.

Before claiming original-game compatibility, the project must choose and
complete a real integration route: (a) port the required original gameplay
implementation into source while preserving verified behavior, or (b) build a
controlled binary-compatibility host that loads/isolates the original code and
redirects every reachable GLES/Cocos boundary to the Vulkan/Axmol adapters.
The second route must prove that no GLES/EGL dependency is loaded or invoked.
The current repository state has not completed either route.

This boundary is separate from the Axmol adapter work and must remain visible in
status reports; successful Core tests or an Axmol APK build do not prove the
original game is playable.
