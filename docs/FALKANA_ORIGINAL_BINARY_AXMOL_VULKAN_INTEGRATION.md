# Falkana: original Geometry Dash binary + Axmol Vulkan integration

## Verified original APK evidence
- Geometry Dash 2.2081 Android ARM64 APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.
- Native object: `libcocos2dcpp.so`, ELF64 AArch64.
- Its dynamic dependencies include `libGLESv2.so`, `libfmod.so`, `liblog.so`, `libz.so`, `libdl.so`, `libstdc++.so`, `libm.so`, and `libc.so`. The undefined-symbol table also imports actual GLES entry points including `glDrawArrays`, `glBindBuffer`, `glFramebufferTexture2D`, `glTexImage2D`, `glBindFramebuffer`, `glCompileShader`, `glDrawElements`, `glUseProgram`, and `glReadPixels`; this is direct evidence that the original binary executes the GLES renderer, not merely that the APK declares GLES.
- The dynamic symbol table contains both game classes (`PlayerObject`, `GJBaseGameLayer`, `GameObject`) and extensive Cocos2d runtime code (`CCNode`, `CCSprite`, `CCDirector`, `CCGLProgram`, etc.). Useful verified ARM64 ELF VAs include `PlayerObject::update(float)` at `0x0063f4d8` (3324 bytes), `PlayerObject::updateJump(float)` at `0x00634c40` (4284 bytes), `PlayerObject::updateMove(float)` at `0x0062b290` (5512 bytes), `GJBaseGameLayer::update(float)` at `0x0089d808` (4392 bytes), and `GJBaseGameLayer::updateTimeWarp(float)` at `0x00854904` (136 bytes). These are symbol addresses in the original ELF, not safe call targets until ABI and object lifetime are reconstructed.
- The research artifact (Actions run 47440308407, artifact 15898316095) contains ELF metadata and Ghidra symbol/disassembly exports, but not the original APK or full native library bytes. The original APK is in Dropbox at `/GeometryDash/Geometry_Dash_2.2081.apk`.

## Architectural consequence
The original native library is a monolithic game-plus-engine binary, not a standalone physics library. Directly linking/loading it alongside Axmol would retain its Cocos2d runtime and GLES dependency, with duplicate object models and an incompatible rendering lifecycle. Falkana must remain Vulkan-only; do not add GLES fallback to make this binary run.

The original library remains the reference for exact behavior until we can isolate game routines safely. The actual native ELF bytes, ABI/layout, constructors, destructors, object ownership and call dependencies must be recovered before invoking original C++ methods from another runtime. Where isolation is not safe, port only verified game logic from disassembly and compare it against original behavior. Do not replace it with approximate physics.

## Integration architecture
```
Original APK resources (levels, atlases, plist, audio, config)
             |
       Original-resource adapter
             |
       Falkana data model
             |
 Original behavior adapter / verified gameplay core
 (PlayerObject + GJBaseGameLayer semantics, not Cocos renderer)
             |
 Deterministic ordered simulation on main thread
             |
       Axmol scene adapter
             |
 Vulkan 1.1+ render graph and presentation
```

Axmol owns scene graph, rendering, input/audio lifecycle, resource management and presentation. Original data and verified gameplay semantics are preserved. The current `GdLevelObjectStream` and `AxmolGdLevelScene` are loader/renderer scaffolds, not the complete original game runtime. `PlayerMotionKernel` remains a prototype, not production RobTop physics.

## Physics and object state
Treat `PlayerObject::update`, `updateJump`, `updateMove`, `flipGravity`, ground/slope collision, object collision and `ringJump` as connected routines. Preserve buffered input, original state flags, timewarp and the distinct delta domains in `PLAYEROBJECT_22081_MAPPING.md`. Keep player updates, collision response, trigger dispatch, portals, checkpoints and dual-player state in deterministic order on the main thread.

## Motion vectors and depth
- Track stable object IDs and previous/current transforms after gameplay updates and camera/trigger transforms. Compute screen-space NDC motion from previous/current clip positions, including camera movement. New, removed, teleported or discontinuous objects have invalid history.
- Object-center motion is not per-pixel motion for rotated, scaled, animated, partially occluded or deforming sprites. Correct output must be evaluated per covered fragment from current/previous transforms and matching local vertex coordinates.
- Geometry Dash is 2D. Unless actual 3D geometry is present, depth is synthetic layer/Z ordering with a documented mapping and validity mask, not physical camera depth.
- The current temporal prototype performs a color pass plus separate motion and depth scene traversals (up to three scene renders), swaps materials and creates per-object ProgramStates. This is experimental and too costly to enable by default.
- Target a Vulkan-only multi-render-target pass: attachment 0 scene color, attachment 1 signed screen-space motion, attachment 2 synthetic linear layer depth plus validity. Render each compatible object once. Preserve alpha test, blend mode, color, z-order and texture semantics; mark unsupported materials invalid rather than changing their appearance.
- Keep UI/HUD separate from scene history. Double-buffer auxiliary targets and invalidate history on load, retry/death, pause/resume, resize/rotation, camera discontinuity, surface recreation or skipped frames. Keep data GPU-resident; no full-frame CPU readback.

## Multithreading
Main thread owns authoritative player state, collisions, triggers, portals, checkpoints, dual-player synchronization, Axmol node mutation and final Vulkan queue submission/presentation.

Workers may process immutable jobs: APK/level parsing, decompression, property decoding, section-index construction, collision-candidate preparation from snapshots, texture decode/transcode and CPU upload staging, immutable visibility/instance buffers, and offline ELF/Ghidra analysis.

Workers must not mutate live gameplay state, trigger order, Axmol nodes or Vulkan resources without explicit ownership/transfer synchronization. Publish completed work at frame boundaries and reuse preallocated buffers. Existing Axmol JobSystem preprocessing is not evidence that gameplay physics is parallel.

## Performance order
1. Establish stable Vulkan 1.1+ initialization and frame pacing.
2. Load original resources with bounded async I/O/decompression; perform GPU uploads on a valid render/transfer queue.
3. Keep collision/trigger candidate indexing independent from visual culling; visual culling never suppresses gameplay.
4. Batch compatible atlas/material/blend groups without changing original draw order.
5. Remove per-frame allocations and per-object ProgramState creation; cache material/pipeline variants and reserve queues.
6. Add instancing only for compatible sprites after profiling proves CPU submission is a bottleneck.
7. Add single-pass motion/depth attachments only if measured temporal benefits exceed GPU and bandwidth cost.
8. Measure CPU/GPU frame time, draw calls, memory, thermal behavior and input-to-present latency on Galaxy M14 / Adreno 610. No performance gain is claimed before device measurements.

## Vulkan hard gate
- Require physical-device Vulkan API >= 1.1 before logical-device creation; loader version alone is insufficient.
- No GLES/OpenGL fallback.
- Query every optional feature through the correct Features2 chain; extension presence alone is not proof that its feature bit is supported.
- Keep EDS2/EDS3 disabled until all used feature bits are queried and supported.
- A successful compile or APK build does not prove `vkCreateDevice` works; validate on the target phone.

## Immediate gates
1. Extract and retain the actual `lib/arm64-v8a/libcocos2dcpp.so` bytes from the immutable original APK and record build ID/hash. The current research ZIP does not contain them.
2. Inspect program headers, relocations, init arrays, dynamic/full symbol tables and call dependencies; separate game symbols from Cocos runtime symbols.
3. Recover exact `PlayerObject`/`GJBaseGameLayer` layouts and lifetime requirements before native calls.
4. Determine which gameplay routines can be isolated safely and which require verified porting.
5. Implement original-resource loading and the Vulkan render graph independently, then connect gameplay data to Axmol presentation.
6. Keep unverified temporal and threaded paths disabled by default.

This is an evidence-based integration plan, not a claim that the original binary has already been separated, that per-pixel motion/depth is complete, or that the original game is running on Axmol.
