# OpenGD Performance Audit for Falkana

Audit date: 2026-12-04
Upstream: https://github.com/Open-GD/OpenGD (main)
Purpose: record performance techniques that are visibly implemented in the inspected OpenGD source, distinguish them from future plans, and define safe candidates for Falkana.

## Scope and important limitation

OpenGD's README explicitly describes the repository as unmaintained and says gameplay is being rewritten and levels are not currently playable. It states an intention to improve performance through new engine features and C++ enhancements, with multithreading planned for the future. This audit therefore does not treat OpenGD as a finished, production-validated performance implementation.

OpenGD is already built on Axmol. The techniques below are application/game-code techniques in OpenGD, not proof that every technique is an Axmol engine feature or that they outperform the original Geometry Dash in a controlled benchmark.

## Verified techniques in the inspected source

### 1. Sprite batching by render layer and blend mode

`Source/BaseGameLayer.cpp`, `initBatchNodes()` creates multiple `ax::SpriteBatchNode` instances for the main game atlas, separated into background/foreground layer bands (B1-B4 and T1-T3), with paired blending and non-blending batches. It also creates dedicated glow and secondary-atlas batches.

Falkana candidate:
- Preserve render ordering and blend semantics while routing sprites through Axmol batching.
- Measure draw calls, texture switches, and CPU submission cost before changing batch boundaries.
- Avoid merging batches that require different blend functions, texture atlases, or strict ordering.

### 2. Spatial partitioning of level objects

`BaseGameLayer::loadLevel()` finds the farthest object X coordinate, allocates `_sectionObjects` buckets, and assigns each object to a section using `sectionForPos(x)`, where a section is approximately 100 world units wide. This creates a spatial index that can support local object access rather than scanning every object for every operation.

Falkana candidate:
- Retain a spatial index, but verify the original game's exact query and update semantics first.
- Add a camera-visible/nearby section query only where it preserves trigger, collision, and off-screen update behavior.
- Test dense levels and long-distance triggers to prevent incorrect culling.

### 3. Allocation reduction during level parsing

`BaseGameLayer::createObjectsFromSetup()` calls `_allObjects.reserve(objData.size())` before creating objects. The level parser also uses string views when splitting serialized level data, reducing intermediate string copies in this path.

Falkana candidate:
- Reserve known object counts and reuse temporary buffers where ownership/lifetime is clear.
- Keep parsed string-view lifetimes bounded by the source level buffer.
- Profile allocations during load before adding pools or custom allocators.

### 4. Avoiding unnecessary cascade-opacity propagation

After object placement, `loadLevel()` calls `object->setCascadeOpacityEnabled(false)` for each game object before its initial update. This avoids inherited opacity propagation for those nodes where the game code manages opacity through its own channels.

Falkana candidate:
- Apply only to nodes whose opacity behavior is explicitly controlled by the level/effect system.
- Verify group opacity, color triggers, blending, and fade effects before enabling this globally.

### 5. Load-time benchmark instrumentation

The level setup and object-creation section is wrapped by `BenchmarkTimer("load level")`. This is useful instrumentation, not itself an optimization.

Falkana candidate:
- Keep stage-level timing for decompression, parsing, object construction, texture acquisition, and first frame.
- Record peak memory and allocation counts in addition to elapsed time.

### 6. Optional engine modules disabled at build configuration

The upstream CMake configuration disables several Axmol extensions/features not used by the current OpenGD target, including 3D, 3D physics, navigation mesh, Spine, DragonBones, FairyGUI, Lua, Effekseer, and several media/web modules. Some GUI/ImGui/Inspector extensions remain enabled.

Falkana candidate:
- Build only the Axmol modules actually required by retained game systems.
- Audit dependencies before disabling any module; do not remove audio, UI, particle, shader, or platform support needed by the original game.
- Compare APK size, native memory, and build/link impact.

## Not implemented / not proven

- Multithreading: the inspected `BaseGameLayer.cpp` has `USE_MULTITHREADING` commented out. README describes multithreading as a future plan. Do not describe OpenGD as already multithreaded.
- Particle batching: a `ParticleBatchNode` line is commented out in `initBatchNodes()`; it is not an active optimization.
- No verified claim is made here about a custom multithreaded renderer, GPU-driven object culling, automatic draw-call merging beyond the explicit batch nodes, or a measured FPS gain.
- The Android `AppDelegate` currently returns a fixed 60 Hz refresh rate outside desktop platforms and sets the animation interval from that value. This is a frame-loop setting, not a variable-refresh/high-refresh implementation.

## Falkana integration order

1. Preserve Axmol's renderer and resource lifecycle; keep GLES/Vulkan selection in the engine boundary.
2. Port the safe batching layout and section index behind Falkana adapters, after behavior/order tests.
3. Add allocation and load-time profiling before introducing pools or parallel work.
4. Keep simulation and collision authoritative on the gameplay thread until deterministic scheduling and thread-safety are demonstrated.
5. Add worker-thread tasks only for independent operations (for example, decompression or parsing into immutable staging data), then publish results on the engine thread.
6. Compare each change against a fixed set of representative levels using frame-time percentiles, draw calls, texture switches, CPU time, and peak memory.

## Relationship to the original Geometry Dash

These OpenGD techniques are candidates for the Axmol/Falkana implementation. They do not automatically migrate RobTop's original game code or preserve original Geometry Dash behavior. The original 2.2081 native library remains a compiled Cocos-dependent binary; its game logic must be ported or integrated through a separately validated source/compatibility strategy. Do not call this a completed replacement of the original game.
