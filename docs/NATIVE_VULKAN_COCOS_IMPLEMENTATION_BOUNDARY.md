# Native Vulkan path — implementation boundary and next code unit

Status: implementation contract; no renderer PASS is claimed.

## Non-negotiable target
- Retail Geometry Dash Android 2.2081 remains the application.
- Keep the original Cocos2d-x engine and `libcocos2dcpp.so` initially.
- Keep gameplay/update order, physics, collision, audio, assets, saves, input and Geode owned by the original game.
- Replace the GLES/EGL presentation path with a native Vulkan 1.1 host and a real GLES-semantics-to-Vulkan backend.
- Axmol and ANGLE are out of scope. Do not route GLES calls to ANGLE or another GLES driver.

## Important correction: the old 84-symbol proxy is not a Vulkan backend
The existing `tests/angle-host-probe/tools/generate_gles_proxy.py` generates ARM64 stubs that forward symbols to a GLES function table. Its companion runtime resolves those targets from a GLES library / getProcAddress. That is an ANGLE/GLES dispatch experiment, not a GLES-to-Vulkan translator. It must not be copied into this branch as the renderer.

A native Vulkan compatibility DSO must implement GLES state and object semantics itself. A function table of forwarded GLES pointers would simply keep the GLES driver in the rendering path and violate the project goal.

## Runtime architecture
1. The retail Java Activity creates a plain `SurfaceView` (not `GLSurfaceView`) and preserves the original Activity, audio, input, pause/resume and save lifecycle.
2. A native render thread receives the `Surface` and owns the `ANativeWindow` lifecycle.
3. The host creates Vulkan 1.1 instance, Android surface, graphics/present queue, swapchain, command pool/buffers, synchronization and render targets.
4. A Vulkan backend implements the imported GLES2 API: handles/lifetimes, shader/program compile-link, uniforms/attributes, buffers, textures, FBO/RBO, raster state, draw calls, resource deletion and context recreation.
5. Only after the host owns a valid Vulkan render context may it call the original Cocos `nativeInit` / `nativeRender` callbacks on the designated render thread. The exact callback signatures and initialization ordering must be taken from the audited 2.2081 DEX, not guessed.
6. Geode remains loaded in the retail process. Mods that issue raw GLES calls require compatibility validation against the implemented GLES subset.

## Staged proof gates
- H1: plain SurfaceView lifecycle and Vulkan 1.1 surface/swapchain on the target device.
- H2: command-buffer submit and present of a visible test frame; resize, pause/resume and surface recreation pass.
- H3: extract the exact retail Cocos GLES import manifest (currently audited as 84 symbols) and verify every relocation binds to our DSO, not system GLES.
- H4: implement and test GLES semantics in dependency order; no silent no-op stubs.
- H5: original Cocos menu and gameplay render through Vulkan; verify touch, audio, physics, collisions, level transitions, pause/resume, saves and Geode.
- H6: compare frame output and gameplay against the untouched retail build on Adreno 610.

## Safety and correctness constraints
- Never force `eglDestroySurface` from another thread.
- Never create a Vulkan surface while EGL still owns the same native window.
- Do not claim that `ANativeWindow_acquire`, a Vulkan instance, or a swapchain alone converts Cocos rendering.
- Do not use a fake EGL context, system GLES forwarding, ANGLE, or a clear-only frame as proof of retail rendering.
- Keep the original Cocos ELF hash and Build ID recorded and unchanged unless a verified host integration requires a minimal patch.

## Current repository evidence / blocker
- The repository has an ANGLE-oriented retail APK patcher and a standalone ANGLE diagnostic host. Neither is a native Vulkan retail host.
- The existing Vulkan Geode mod runs too late to replace the Activity's EGL ownership and cannot by itself intercept Cocos imports before relocation.
- The exact retail Java lifecycle has been audited, but there is no checked-in native-Vulkan retail host, no GLES-semantics Vulkan DSO, and no on-device Vulkan-presented Cocos frame.
- The next safe code unit is an isolated `tests/native-vulkan-retail-host/` SurfaceView + JNI Vulkan smoke host. It must be independent of Axmol and ANGLE, build as an Android test target, and pass H1/H2 before any retail Activity patch is enabled.

## Status vocabulary
- `DESIGN`: architecture recorded only.
- `BUILD_PASS`: Android target compiles.
- `HOST_PASS`: Vulkan submit/present and lifecycle verified on device.
- `RELOCATION_PASS`: all audited Cocos GLES imports bind to the compatibility DSO.
- `RETAIL_RENDER_PASS`: original Cocos menu/gameplay visibly rendered through native Vulkan.
Never promote one status to another without its evidence.
