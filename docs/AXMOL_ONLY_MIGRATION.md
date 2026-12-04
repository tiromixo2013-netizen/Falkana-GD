# Axmol-only engine policy

Status: mandatory architecture decision for Falkana.

## Decision

Falkana uses **Axmol as its only engine**. Cocos2d-x is not a runtime dependency, fallback engine, optional backend, or second engine target.

Important upstream finding: the inspected OpenGD `main` source is already Axmol-based. Its CMake configuration uses Axmol build variables and its application/game classes use the `ax::` namespace and Axmol headers (for example `platform/Application.h`, `2d/Layer.h`, `2d/Sprite.h`). Therefore, do not perform a blind global rename or attempt to replace a Cocos2d engine that is not present in this upstream revision.

## What must be removed / prohibited in Falkana

- No Cocos2d-x SDK download or Cocos2d-x submodule.
- No `cocos2d::` runtime namespace or Cocos2d-x engine target.
- No Cocos2d-x Gradle module or Android native dependency.
- No Cocos2d fallback path.
- No compatibility shim that silently routes Falkana to a second engine.

When importing upstream files, retain required OpenGD/Axmol license notices and review any third-party code individually.

## Axmol integration contract

- Pin Axmol to commit `e0e8181770ff914e54ae33be61dab2595430303c` for the first v3 development prototype. Do not track a moving branch in reproducible builds.
- All scene graph, renderer, texture, audio, and platform lifecycle calls go through Axmol.
- Falkana gameplay/simulation code must not depend directly on renderer-specific APIs.
- Keep the renderer selection layer as a capability gate for Axmol's Android backends; it is not a second renderer implementation.
- Android target: ARM64 first; GLES 3.x required. Vulkan 1.1+ is enabled only after compile-time backend support and runtime API-version checks pass.
- Do not claim that an Android APK works until an actual NDK/Gradle build and device launch have succeeded.

## Migration of upstream OpenGD code

The migration is a **Falkana product refactor on top of Axmol**, not a Cocos2d-to-Axmol engine port:

1. Import/audit OpenGD source selectively, preserving GPL-3.0 notices.
2. Keep Axmol-dependent presentation classes at the presentation boundary.
3. Extract deterministic gameplay state, movement, collision, triggers, and level timing from scene/render code where feasible.
4. Route the simulation through Falkana's fixed-step clock only after matching original gameplay timing with tests.
5. Replace project identity, application shell, settings, and startup flow with Falkana.
6. Add Omni Mods GD and the versioned mod API without making the engine depend on the mod manager.

## Verification checklist

- [ ] No Cocos2d-x dependency in Falkana CMake, Gradle, or native link configuration.
- [ ] Axmol commit is pinned and fetched reproducibly.
- [ ] Android ARM64 GLES build succeeds.
- [ ] Android Vulkan build succeeds where the selected Axmol revision supports it.
- [ ] Runtime backend probes correctly reject unsupported devices.
- [ ] Fixed-step gameplay tests pass independently of render FPS.
- [ ] A minimal Android APK launches on a physical device.

Until these checks pass, this policy and the existing interfaces are architecture work, not a completed engine integration.


## Temporal motion and depth feed

Falkana now includes `Core/MotionDepthProvider.h/.cpp`, a renderer-independent per-object feed for temporal reconstruction:

- `motionNdc`: current normalized-device-coordinate position minus the same object's previous consecutive-frame position. Because the position is screen-projected, camera movement is included when the scene adapter supplies positions after the active camera transform.
- `depthView`: positive linear view-space depth for the current sample, supplied by the active camera transform (not the nonlinear hardware depth-buffer value).
- `hasPrevious`: false on first observation or after a missing frame, so temporal consumers can reject invalid history.

The API is registered in `falkana_core` and has a dedicated CTest. It is deliberately a data contract, not a claim that the Axmol scaffold already emits GPU motion-vector or depth textures. The next renderer integration step is an Axmol scene/camera adapter that submits visible object positions and linear depth during the frame, followed by an optional GLES 3.x render-target depth pass if a true per-pixel depth texture is needed. Temporal upscalers can consume the per-object feed after that adapter is connected.


### Axmol camera adapter

`App/Android/AxmolMotionDepthCapture.h/.cpp` now bridges Axmol's `SceneRenderState` into `MotionDepthProvider`. It transforms each node's local anchor point through its world transform and the active camera view-projection matrix, divides by clip W to produce NDC coordinates, and obtains camera-space depth from Axmol's render state. The caller must invoke `beginFrame(frameId)` once per rendered frame and `capture(stableObjectId, node, renderState)` for each visible object to track.

This is object-level motion/depth metadata, not yet a full-screen per-pixel G-buffer. The next step for pixel-level temporal algorithms is an Axmol render pass that writes motion and linear depth into dedicated GLES 3.x render targets; the current adapter does not claim that pass is already installed.


### Dual-backend temporal data contract

The motion/depth data model is backend-neutral. The same NDC motion vectors, positive linear view depth, and previous-frame validity are consumed regardless of whether Axmol is built with GLES 3.x or Vulkan 1.1+. The scene/camera capture adapter runs above the graphics API. For GPU-resident per-pixel outputs, use Axmol's render-target/RHI layer so GLES maps to framebuffer/texture resources and Vulkan maps to image/render-pass resources; do not duplicate the gameplay motion calculation or temporal history logic per backend. Runtime selection must still verify that the selected backend is compiled and supported by the device.


### Compact GPU auxiliary targets

`EngineAdapter/TemporalAuxiliaryTarget.h/.cpp` now allocates two Axmol render targets using `RGBA8`, the portable color-renderable format for the GLES 3.x baseline and Vulkan:

- Motion target: two 16-bit signed NDC components packed into RGBA8 (R/G = X, B/A = Y).
- Depth target: 24-bit normalized linear view depth in RGB and validity in A, with a D24S8 attachment for nearest-fragment visibility.
- Both targets are created through Axmol `RenderTexture` and `RenderTexturePass`, so the selected backend owns the native GLES framebuffer or Vulkan image/render-pass resources.

**Current limitation:** the targets can be allocated, cleared, and bracketed by render passes, but no scene geometry is yet drawn with the required override material. Therefore they are GPU-ready storage, not yet populated per-pixel motion/depth maps. The next implementation task is the Axmol override material/vertex path that writes the packed channel contract. The current object-level motion/depth feed remains available independently.

The byte layout is implemented and unit-tested in `Core/TemporalAuxiliaryEncoding.h/.cpp`: motion X/Y each use a 16-bit UNORM pair mapped symmetrically over the configured NDC range (default ±2); linear depth uses big-endian 24-bit RGB normalized over the camera near/far interval, and alpha=255 marks a valid sample (alpha=0 rejects it). The GLES/Vulkan material shader must use this exact channel order and mapping.


### Temporal capture shader and Android asset build

- `EngineAdapter/shaders/falkana_temporal_vs.hlsl` transforms each Sprite2D vertex with current and previous MVP matrices and computes positive view depth from the current model-view matrix.
- `EngineAdapter/shaders/falkana_temporal_fs.hlsl` samples source texture alpha, rejects transparent texels, then writes either packed NDC motion or packed 24-bit linear depth according to `u_OutputMode`.
- The two render targets both carry D24S8 attachments so the eventual draw path can apply matching depth/occlusion tests.
- CMake compiles these HLSL sources through Axmol's `ax_add_shader_target_for` for the selected RHI. Android output is staged at `proj.android/app/build/runtime/axslc/custom`, which Axmol's Gradle asset-copy task packages under `assets/axslc/custom`.

**Integration status:** the shader sources and build target are now present, but no scene traversal/override-material draw hook currently binds them to Geometry Dash objects. A caller must supply current/previous MVP, model-view, history-valid, near/far, output mode, source texture, and the matching depth-test state. The current Sprite2D vertex path assumes rigid local vertices; animated/deformed meshes need previous-frame vertex positions or a deformation history buffer. Until that draw hook is integrated, the render targets remain cleared storage rather than populated screen-space maps.

A per-sprite binding helper is also available in `EngineAdapter/TemporalAuxiliaryShader.h/.cpp`. It loads the compiled custom program, caches a separate `ProgramState` per stable object ID (so queued draw commands do not share mutable per-object uniforms), and binds current/previous MVP, model-view, history validity, output mode, depth range, motion range, alpha threshold, and the sprite's source texture. Call `apply(..., depthOutput=false)` during the motion traversal and `apply(..., depthOutput=true)` during the depth traversal; call `forgetObject(id)` when the object is destroyed. This is a usable per-sprite material primitive, but a scene-level capture coordinator still needs to traverse visible objects twice and configure depth-test/write state for both targets.

`EngineAdapter/TemporalAuxiliaryCapture.h/.cpp` adds the two-pass coordinator. The caller supplies a `prepareMaterials(depthPass)` callback to update each visible sprite's per-object state, and a `drawScene()` callback that queues the Axmol scene traversal while the corresponding render-target pass is active. It guarantees the motion pass is ended before starting depth, and returns failure if either preparation stage fails. The actual Geometry Dash scene traversal remains pending because the game scene has not yet been migrated into Axmol.
