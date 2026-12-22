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
- `CocosNodeBindingRegistry.h`, `CocosNodeTreeCompat.h`, `CocosNodeArrayCompat.h`: identity, scene-tree and child-order bridge.
- `CocosNodeCompat.h`: narrow mapped-node accessors.
- `Gd22AxmolRuntime.*`: mapped action, sprite, transform, scheduler and lifecycle operations.
- `Gd22PointerCompat.*`: Axmol pointer listener adapter.
- `Gd22AudioCompat.*`: audio facade.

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
