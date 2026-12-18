# Geode Native Vulkan Renderer Takeover

## Scope

This work remains inside the original Geometry Dash Android process as a Geode mod.
It does not package a replacement APK, use ANGLE, translate GLES calls, or use Axmol.

## Verified integration points in the current branch

- `Mods/Geode/vulkan-diagnostics/src/main.cpp` includes
  `<Geode/modify/CCDirector.hpp>` and declares
  `class $modify(FalkanaProbeDirector, CCDirector)`.
- Its `drawScene()` override is a real Geode hook. It performs one-time
  diagnostics and then calls `CCDirector::drawScene()`; it is not a renderer
  takeover and does not split update from rendering.
- The mod captures and retains the game's `ANativeWindow` from
  `eglCreateWindowSurface` on the observed GLSurfaceView thread.
- Pass-through EGL observers track successful `eglMakeCurrent(...NO_SURFACE,
  NO_CONTEXT)` on the game GL thread and successful destruction of the exact
  captured game `EGLSurface`. A separate Vulkan feasibility probe waits for
  both conditions before creating its own Android Vulkan surface. It times out
  without forcibly detaching EGL. This is ownership-safety instrumentation,
  not a permanent EGL shutdown or a renderer handoff.
- `stageAndLoadNativeVulkanBridge()` stages the two ARM64 bridge DSOs from
  Geode resources and calls `falkana_vk_bootstrap_init_v1()`.
  The mod does not yet call the bridge's `falkana_vk_start_v1()` with the
  captured game window as a live renderer takeover.
- `NativeHostBridge/include/falkana_vk_bridge_api.h` exposes start,
  surface-change, pause, resume and stop entry points.
- `NativeHostBridge/backend/src/falkana_vk_backend.cpp` creates a Vulkan 1.1
  instance/device/surface/swapchain and presents a clear-color frame only.
  It has no Geometry Dash sprite/scene renderer.
- `Gd22081GlesImportManifest.h` and `Gd22081GlesAbi.h` are an 84-symbol
  import/signature audit. They are not a renderer or a Vulkan translation layer.

## Frame-boundary analysis

The existing Geode hook is at the right high-level function, but calling the
original method still runs the complete Cocos frame. The Cocos 2.2.3 fork
reference implementation orders the work as follows:

1. Calculate delta time.
2. Update the scheduler when not paused.
3. Clear the render target.
4. Apply a pending scene transition.
5. Visit the running scene and notification node.
6. Render optional statistics.
7. Swap buffers and update frame statistics.

The fork is based on an older Geometry Dash release. Its source is useful
reference material, not proof of exact 2.2081 implementation. The 2.2081 ELF
audit confirms that the game and substantial Cocos implementation are defined
inside `libcocos2dcpp.so`; it exports many Cocos symbols but has no unresolved
Cocos class imports. The exact 2.2081 function body and object ABI must be
matched to the existing disassembly/symbol artifacts before reproducing its
internal sequence in a hook.

## Safe takeover design

- Keep original frame timing, scheduler/game updates, pending-scene transition,
  pause/resume, touch dispatch, audio, and save paths alive.
- Replace only the scene-render/present portion after the update phase.
- Do not simply skip original `drawScene()`: that also skips scheduler updates
  and scene transitions.
- Do not call original scene visit and then draw Vulkan over it: this still
  executes the GLES renderer and is not a direct replacement.
- Build a renderer-facing scene snapshot from live Cocos objects while
  preserving transforms, z-order, opacity/color, texture identity/UVs,
  blend state, clipping, labels, particles, and draw ordering.
- Convert that snapshot into Vulkan resources and command buffers. This is a
  native scene renderer, not a GLES-call translator.
- Transfer presentation ownership of the Android native window only after
  the old EGL surface is detached/destroyed and the Vulkan swapchain is ready.
  The existing observer can prove a lifecycle release event; it does not
  itself cause that release.
- Retain/release `ANativeWindow` references correctly and provide a rollback
  path until Vulkan rendering and gameplay behavior are verified on device.

## Backend synchronization hardening (2026-12-18)

The clear-only backend was updated to remove one concrete Vulkan synchronization hazard:

- The render-finished semaphore is now allocated per swapchain image, rather than reusing one semaphore for every present. The semaphore associated with an image is signaled for that image and passed to its corresponding present operation.
- The acquire semaphore remains single-frame because this backend submits only one frame at a time and waits for its submit fence before acquiring again.
- The submit fence is reset only after image acquisition and command-buffer recording succeed. An acquire failure therefore no longer leaves the fence unsignaled before any submission was made.
- Per-image present semaphores are destroyed with the swapchain and recreated when the swapchain is rebuilt.

This is a source-level synchronization correction only. It has not yet been compiled or exercised on the target device. It does not add a frame loop or scene rendering.

## Android presentation queue and surface lifecycle (2026-12-18)

The backend now creates the Android Vulkan surface before physical-device/queue selection and selects a queue family only when it supports both graphics commands and presentation to that exact surface. This avoids choosing a graphics-only queue and discovering the incompatibility after device creation.

On Android window/surface changes, the old swapchain and surface are destroyed, a surface is created for the replacement native window, and the retained queue family's present support is checked again before creating the replacement swapchain.

This remains source-level work: no Android NDK build, Geode package, or target-device runtime test has been produced by these commits. If a replacement surface is not presentable by the selected queue, the backend reports failure; it does not silently switch devices or queues after logical-device creation.
 
## Vulkan query-result validation (2026-12-18)

The backend now checks the return values from both surface-format enumeration calls and both swapchain-image enumeration calls. It rejects empty format/image lists and resizes the image vector to the count actually returned by the driver. Device-extension enumeration also rejects an empty extension list before allocating/querying it.

These checks prevent the backend from continuing with uninitialized or incomplete format/image arrays when a driver query fails. They do not change the clear-only rendering scope and have not yet been compiled or runtime-tested on Android.

## Partial-startup cleanup and synchronization checks (2026-12-18)

Backend startup now clears stale diagnostic state before a fresh initialization attempt and runs the common teardown path if instance, device, surface, swapchain, or the initial clear/present fails. This prevents partially created Vulkan objects and the retained Android window from being left alive until a later retry. The redundant second destruction loop for per-image present semaphores was removed; those semaphores are already destroyed by swapchain teardown.

The backend also checks the result of `vkResetFences` before submitting work and skips physical devices whose queue-family count is zero.

These are source-level lifecycle/synchronization hardening changes. They do not add scene rendering, and no Android build or device test has been run.

## Build-target separation audit (2026-12-18)

The repository-root `CMakeLists.txt` still fetches, configures, and links Axmol for the separate Android shared-library/app target. That target is not the Geode mod and does not satisfy the current no-Axmol, original-Geometry-Dash-process requirement. Do not treat a successful root Android app build as proof of the Geode renderer takeover. The Geode mod has its own `Mods/Geode/vulkan-diagnostics/CMakeLists.txt`; the native backend is currently built separately and staged as ARM64 resources under `resources/vulkan`.

The current Geode startup path stages and loads the bootstrap bridge, while the separate non-invasive probe checks Vulkan loader/device capability. It does not call the backend's live surface-start entry point. The feasibility log was corrected to report the actual blocker: no native Geometry Dash scene renderer and no update/render split, rather than incorrectly reporting that the early bridge is absent.

## Current blockers

1. The exact 2.2081 `CCDirector::drawScene()` implementation and the scene
   node/render ABI have not yet been recovered into a verified source-level
   frame split. The older fork is reference material only.
2. The current hook does not split update from render.
3. There is no Geometry Dash scene snapshot or Vulkan scene renderer.
4. The backend currently clears/presents only; sprite, texture, shader,
   batching, clipping, label and particle rendering are absent.
5. The captured native window and EGL-release observation are not yet wired
   into a controlled, reversible live renderer takeover.
6. Swapchain recreation, queue-family present support and per-frame
   acquire/present synchronization require hardening before live takeover.

## Acceptance criteria

- Geode mod loads in retail GD 2.2081 without APK replacement.
- Scheduler, scene transitions, touch, audio, pause/resume and save behavior
  remain functional.
- Vulkan command buffers draw actual game scene content, not only a clear color.
- No GLES-to-Vulkan translation layer is present.
- Runtime evidence confirms the game's frame is presented by the native Vulkan
  swapchain on the target Android device.
- A distributable `.geode` is produced and validated only after build and
  runtime checks pass.
