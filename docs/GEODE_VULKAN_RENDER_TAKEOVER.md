# Geode Native Vulkan Renderer Takeover

## Scope

This work remains inside the original Geometry Dash Android process as a Geode mod.
It does not package a replacement APK, use ANGLE, translate GLES calls, or use Axmol.

## Verified integration points

- `Mods/Geode/vulkan-diagnostics/src/main.cpp` already includes
  `<Geode/modify/CCDirector.hpp>` and declares
  `class $modify(FalkanaProbeDirector, CCDirector)`.
- Its `drawScene()` override is a real Geode hook. At present it performs
  one-time diagnostics and then calls `CCDirector::drawScene()`; it is not
  a renderer takeover.
- The same mod observes `eglCreateWindowSurface` and retains the
  `ANativeWindow` associated with the GLSurfaceView render thread.
  These are pass-through observers; they do not transfer presentation ownership.
- `NativeHostBridge/include/falkana_vk_bridge_api.h` exposes
  `falkana_vk_start_v1(native_window, width, height)` and surface lifecycle
  entry points to Geode.
- `NativeHostBridge/backend/src/falkana_vk_backend.cpp` currently creates a
  Vulkan 1.1 instance/device/surface/swapchain and presents a clear-color frame.
  It does not render Geometry Dash content.
- `Gd22081GlesImportManifest.h` and `Gd22081GlesAbi.h` are an 84-symbol
  import/signature audit only. They are not a renderer, hook table, or Vulkan
  implementation.

## Required frame split

The Cocos 2.2.3 reference implementation of `CCDirector::drawScene()` has
this order:

1. Calculate delta time.
2. Update the scheduler when not paused.
3. Clear the render target.
4. Apply a pending scene transition.
5. Visit the running scene and notification node.
6. Render optional statistics.
7. Swap buffers and update frame statistics.

The referenced fork is based on an older Geometry Dash release, so the exact
2.2081 retail implementation must be verified against the existing binary
analysis before relying on every detail. The important architectural boundary
is that scheduler/update and scene traversal are currently coupled in
`drawScene()`.

## Safe takeover design

- Keep the original update/scheduler, pending-scene transition, frame timing,
  pause/resume, touch dispatch, audio, and save paths alive.
- Replace only the scene-render/present portion after the update phase.
- Do not simply skip the original `drawScene()`: doing so would also skip
  scheduler updates and scene transitions.
- Do not call the original scene visit and then draw Vulkan over it; that
  would still execute the GLES renderer and would not be a direct replacement.
- Build a renderer-facing scene snapshot from the live Cocos scene graph,
  preserving transforms, z-order, opacity/color, texture identity/UVs,
  blend state, clipping, labels, particles, and draw ordering.
- Convert that snapshot into Vulkan resources and command buffers. This is
  a scene renderer, not a GLES-call translator.
- Transfer presentation ownership of the Android native window only after
  the Vulkan swapchain is ready and the old EGL surface has been safely
  detached/destroyed. Retain/release `ANativeWindow` references correctly.
- Keep a rollback path until Vulkan rendering and input/gameplay behavior are
  verified on device.

## Current blockers

1. Retail 2.2081's exact `drawScene()` and scene-node implementation still
   need binary/source-level verification; the older fork is reference material,
   not proof of exact compatibility.
2. The current hook does not split update from render.
3. There is no Geometry Dash scene snapshot/renderer implementation yet.
4. The Vulkan backend currently clears/presents only; it has no sprite,
   texture, shader, batching, clipping, or text renderer.
5. The bridge exposes window start/change calls, but the current Geode mod
   does not yet hand off the captured game window to start a live renderer.
6. Swapchain recreation, queue-family present support, and per-frame
   acquire/present synchronization require hardening before live takeover.

## Acceptance criteria

- Geode mod loads in retail GD 2.2081 without APK replacement.
- Scheduler, scene transitions, touch, audio, pause/resume, and save behavior
  remain functional.
- Vulkan command buffers draw actual game scene content, not only a clear color.
- No GLES-to-Vulkan translation layer is present.
- Runtime evidence confirms the game's frame is presented by the native Vulkan
  swapchain on the target Android device.
- A distributable `.geode` is produced and validated only after the above
  build and runtime checks pass.
