# Cocos2d-x to Axmol compatibility boundary

Status: architecture contract and implementation checklist. This document does not claim that the original Geometry Dash binary has already been adapted or that the compatibility layer is complete.

## Goal

Keep Geometry Dash gameplay rules, physics equations, collision responses, trigger semantics, timing and update order unchanged wherever they can be recovered and verified. Translate engine-facing operations at one boundary so Axmol owns the scene graph, resources, input/audio lifecycle and Vulkan presentation. A future renderer/engine replacement should affect the adapter, not the gameplay core.

## Hard constraints

- Android renderer: Axmol Vulkan 1.1+ only. OpenGL/GLES is disabled and is not a fallback.
- Do not link the original `libcocos2dcpp.so` into Falkana as a drop-in game/physics library.
- Do not assume Cocos2d-x and Axmol C++ APIs have identical ABI, object layouts, ownership rules or binary symbols.
- Do not globally rename `cocos2d::` to `ax::`; translate semantic operations explicitly.
- Do not change physics constants or update ordering merely to make an adapter easier to write.
- Every imported source file must retain applicable license notices.

## Why the original shared library is not a direct adapter input

The Geometry Dash 2.2081 ARM64 `libcocos2dcpp.so` is a monolithic game-plus-Cocos2d-x binary. It imports GLES entry points and contains Cocos runtime classes as well as game classes. A thin symbol-name wrapper cannot make its compiled C++ objects binary-compatible with Axmol. Calling its methods safely would require the exact binary, ABI, class layouts, constructors/destructors, allocator and ownership behavior, vtables, relocations and dependent runtime services. Its GLES renderer would also violate Falkana's Vulkan-only policy.

Therefore, the original binary is a behavior/reference source, not a library to load into the Vulkan app. Recover game behavior from original source if legally and practically available; otherwise use disassembly and tests to isolate and port verified gameplay routines. Keep each port linked to its source symbol and confidence level. Never label a partially reconstructed routine as exact.

## Layer boundaries

```
Original level/resource format
          |
    Resource adapter
          |
 Engine-neutral game data
          |
 Original-behavior gameplay core
 (player, collision, triggers, timing)
          |
 Stable engine-facing operations
          |
 Cocos-to-Axmol compatibility facade
          |
 Axmol scene/resource/input/audio lifecycle
          |
 Axmol RHI -> Vulkan 1.1+ -> Android surface
```

The gameplay core must not include Axmol or Cocos headers. The compatibility facade is the only place where imported game-facing engine calls are mapped to Axmol.

## API translation inventory

| Cocos2d-x concept | Axmol destination | Adapter rule |
|---|---|---|
| `CCNode` transforms, children, visibility, z-order | `ax::Node` | Preserve transform composition, anchor behavior, child order and lifetime semantics with tests. |
| `CCScene` / `CCLayer` | `ax::Scene` / `ax::Layer` | Map lifecycle callbacks explicitly; do not move simulation phases into render callbacks. |
| `CCSprite`, `CCSpriteBatchNode` | `ax::Sprite` and Axmol batching facilities | Preserve texture rect, flip, color/opacity, blend, atlas and draw-order behavior. |
| `CCTexture2D`, `CCTextureCache` | Axmol texture/resource APIs | Translate pixel formats, premultiplication, filtering, wrap mode and cache ownership. |
| `CCDirector`, scheduler | Axmol Director/scheduler plus Falkana fixed-step clock | The gameplay clock owns simulation order; render FPS must not alter physics. |
| Touch/key input dispatch | Axmol event dispatcher | Convert coordinates and dispatch ordering without changing buffered-input rules. |
| Audio engine / FMOD bridge | Axmol audio lifecycle plus explicit FMOD adapter if retained | Preserve pause, resume, pitch/timewarp and sound-trigger ordering. |
| `CCGLProgram`, GLES state and framebuffer calls | Axmol shader/RHI/Vulkan pipeline | Recreate shader semantics and blend/depth state in Vulkan; never forward GLES calls. |
| Cocos macros, callbacks and retain/release | Small source-compatibility helpers only where semantics match | No macro may conceal different ownership or asynchronous destruction behavior. |

This table is an inventory, not proof that every Cocos API has a one-to-one Axmol equivalent. Each used API needs a concrete mapping and a test.

## Required implementation units

1. **Engine-neutral contracts**: stable handles, transforms, resource IDs, input events, audio commands and frame-phase events. No engine headers.
2. **Object/lifetime adapter**: explicit create/destroy/retain-equivalent ownership. Axmol reference counting must not be assumed identical to Cocos ownership.
3. **Scene graph adapter**: node hierarchy, transforms, visibility, z-order, scheduling and lifecycle.
4. **Resource adapter**: original plist/atlas/texture/audio/level decoding into Axmol resources with format and color-space parity.
5. **Input/audio adapters**: preserve original dispatch, buffering, pause/resume and timewarp behavior.
6. **Vulkan presentation adapter**: shaders, texture uploads, batching, render targets and temporal auxiliary attachments through Axmol RHI only.
7. **Parity harness**: compare original-vs-Falkana state traces for player position/velocity/gravity/mode, collision decisions, trigger order, timers and checkpoints.

## Physics preservation rules

- Keep original gameplay state and update phases in the engine-neutral core.
- Keep collision candidate generation separate from visual culling; off-screen objects may still affect gameplay.
- Preserve the original distinction between render delta, simulation delta, timewarp delta and fixed-step accumulation.
- Keep authoritative player state, collision response, trigger dispatch, portals, checkpoints and dual-player synchronization deterministic and ordered.
- Do not parallelize authoritative physics or trigger execution. Workers may prepare immutable resource and collision-candidate data only.
- Any optimized path must pass the same deterministic trace tests as its reference path.

## Completion gates

- [ ] Original binary hash/build ID and full native bytes recorded in the research archive.
- [ ] Every required Cocos API used by the game has a mapped Axmol operation or a documented replacement.
- [ ] Ownership/lifetime behavior is tested; no stale handles or double releases.
- [ ] Resource rendering parity is checked for alpha, blend, filtering, atlas coordinates and z-order.
- [ ] Input/audio lifecycle parity is checked.
- [ ] Player modes, collisions, triggers, timewarp and update order pass deterministic trace comparisons.
- [ ] Android ARM64 build proves Vulkan 1.1+ only; no GLES/OpenGL library or backend is linked.
- [ ] Physical-device launch and gameplay test pass on the target phone.

Until these gates pass, the facade is an implementation plan and boundary contract, not a completed Cocos-to-Axmol translation.
